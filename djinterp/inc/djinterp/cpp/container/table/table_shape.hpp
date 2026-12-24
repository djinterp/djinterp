/*******************************************************************************
* djinterp [container]                                           table_shape.hpp
*
* DTableShape: a table's domain and column types, at the type level.
*   The type-level shape of a table - the structural half of the table model
* both declaration front ends (table_builder, table_parser) fold their input
* into. A table is a rank-k tuple T = (T_, I_T, Gamma) (containers.tex, The
* table); this header carries the first two layers for the leading case k = 2,
* rectangular, at the type level:
*     - the domain I_T, a box {0..height-1} x {0..width-1}, and
*     - the cell-type assignment, one type per column (tau_{r,c} = tau_c) -
*       the axis-typed / column-typed reading, of which the cell-homogeneous
*       table (every tau_c equal) is the special case S = empty.
*   What a shape decides. A shape names width, height, and the column types, and
* from those the framework reads which container the built table realizes into
* (DRealizationKind): a static or dynamic height crossed with a homogeneous or
* heterogeneous column list picks static_table / table / record_table. The shape
* is thus the pivot between the surface DSL and the container trio - the builder
* computes a shape, and the realization kind names its backing.
*   Structure only - no cell values. A shape describes the table's type, not its
* contents; the cell values v_i are a separate layer of the model (their
* compile-time encoding is a distinct concern; see the design notes). Keeping
* values out here lets a shape be a pure, value-free type usable on any
* standard.
*   Rectangular, k = 2, for now. Jagged and sparse domains, and rank k > 2 (the
* uniformly-nested F_1[..F_k[tau]..] realized by letting a column type be itself
* a table_shape), are planned siblings kept out of this first cut; the width /
* height / column-type surface generalises to them without disturbing callers.
*   Portability. C++11 baseline (the shape is std::size_t- and
* type-parameterised; no auto NTTP). The _v shorthands are C++14; the concept
* face is C++20.
*
* HOW TO USE
* ----------
*   Include it and describe a table with DTableShape<Height, Cols...>, one type
* per column; DRealizationKind names the container it builds into.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_CONCEPTS (cfg_table.h) turns its concept face off; below C++11
* it is empty. Its concepts need C++20.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table_shape.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dynamic_extent
    --------------
2.  PACK HELPERS
    ------------
3.  table_shape
    -----------
4.  DRealizationKind
    ----------------
5.  realization_of
    --------------
6.  is_table_shape
    --------------
7.  CONCEPTS (C++20 analogs)
    ------------------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_SHAPE_HPP
#define DJINTERP_CONTAINER_TABLE_SHAPE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple, std::tuple_element
#include <type_traits>  // std::true_type, std::false_type
// djinterp
#include "../../djinterp.hpp"                              // framework root
#include "../../../../re_std/cpp/span/dynamic_extent.hpp"  // dynamic_extent
// config
#include "../../../config/cpp/container/table/cfg_table.h"  // D_INTERNAL_TABLE_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  dynamic_extent
//==============================================================================

// dynamic_extent
//   value: the height sentinel for a runtime-sized table - a table whose row
// count is read at runtime (Lifetime: runtime-expressible size), as opposed to
// a height fixed by the type. Mirrors std::dynamic_extent in spirit. The width
// is always a compile-time quantity here (it is the length of the column-type
// list), so only the height admits this sentinel. It is re_std's (equal to
// std::dynamic_extent), the one array.hpp and re_std::span use too.
using re_std::dynamic_extent;


//==============================================================================
// 2.  PACK HELPERS
//==============================================================================
//   Small type-pack utilities used by the shape queries.  Local (rather than
// pulled from dtuple) so a shape is a light, standalone type.

NS_INTERNAL

    // all_same
    //   trait: every type in the pack is identical. An empty or singleton pack
    // is vacuously uniform.
    template<typename...>
    struct all_same : std::true_type
    {};

    template<typename Only>
    struct all_same<Only> : std::true_type
    {};

    template<typename    First,
             typename    Second,
             typename... Rest>
    struct all_same<First, Second, Rest...>
        : std::integral_constant<bool,
            ( std::is_same<First, Second>::value &&
              all_same<Second, Rest...>::value )>
    {};

    // pack_type_at_t
    //   type: the Index-th type of the pack (0-based), via the tuple protocol.
    template<std::size_t Index,
             typename... Types>
    using pack_type_at_t =
        typename std::tuple_element<Index, std::tuple<Types...>>::type;

    // first_type
    //   trait: the first type of a pack, or void for an empty pack. Lazy so it
    // is well-formed at width 0 (where pack_type_at_t<0> would be ill-formed).
    template<bool        NonEmpty,
             typename... Types>
    struct first_type
    {
        using type = void;
    };

    template<typename    First,
             typename... Rest>
    struct first_type<true, First, Rest...>
    {
        using type = First;
    };

NS_END  // internal


//==============================================================================
// 3.  table_shape
//==============================================================================

// DTableShape
//   type: the rank-2 rectangular shape of a table - a height and a list of
// column types. The domain is the box {0..height-1} x {0..width-1}; the cell
// type at column c is the c-th column type (tau_{r,c} = tau_c). Homogeneity is
// derived, not declared: a shape is cell-homogeneous exactly when every column
// type is the same, and axis-typed otherwise.
//
//   Height : the row count, or dynamic_extent for a runtime-sized table.
//   Cols...: the column types; the width is their count.
//
// Example:
//   using grid = DTableShape<3, int, int, int>; // 3 x 3, homogeneous (int)
//   using rec = DTableShape<dynamic_extent, int, std::string, double>;
//                                                 // n x 3 record,
// heterogeneous
template<std::size_t Height,
         typename... Cols>
struct DTableShape
{
    // --- extents ---

    // rank
    //   value: the number of coordinates - 2 for this rectangular row/column
    // shape (a rank-k generalisation lets a column type be a table_shape).
    static D_CONSTEXPR std::size_t rank = 2;

    // width
    //   value: the number of columns (the length of the column-type list).
    static D_CONSTEXPR std::size_t width = sizeof...(Cols);

    // height
    //   value: the number of rows, or dynamic_extent when runtime-sized.
    static D_CONSTEXPR std::size_t height = Height;

    // static_height
    //   value: whether the height is fixed by the type (vs read at runtime).
    static D_CONSTEXPR bool static_height = (Height != dynamic_extent);

    // --- cell types ---

    // is_homogeneous
    //   value: whether one cell type serves every column (S = empty) - the
    // cell-homogeneous table. A width-0 shape is vacuously homogeneous.
    static D_CONSTEXPR bool is_homogeneous = internal::all_same<Cols...>::value;

    // element_type
    //   type: the common cell type when homogeneous (the type of column 0), or
    // void for a width-0 shape. Only meaningful when is_homogeneous is true.
    using element_type =
        typename internal::first_type<(sizeof...(Cols) > 0), Cols...>::type;

    // columns_type
    //   type: the column-type list as a tuple - the axis-typed record's
    // column types, and the row-record type of a heterogeneous realization.
    using columns_type = std::tuple<Cols...>;

    // column_type_t
    //   type: the cell type of column C (tau_c). C must be < width.
    template<std::size_t C>
    using column_type_t = internal::pack_type_at_t<C, Cols...>;
};


//==============================================================================
// 4.  DRealizationKind
//==============================================================================

// DRealizationKind
//   enum: the container family a shape realizes into. A static or dynamic
// height crossed with a homogeneous or heterogeneous column list:
//
//     static_homogeneous -> static_table (constexpr, inline, immutable grid)
//     dynamic_homogeneous -> table (dynamic, cell-homogeneous)
//     static_record -> record_table (fixed height, column-typed record)
//     dynamic_record -> record_table (dynamic, column-typed record) The
// element-mutable but fixed-shape backing (fixed_table) and the bounded /
// keyed / sorted overlays are further refinements the option surface selects
// on top of this base classification; they do not change the family named here.
enum class DRealizationKind
{
    static_homogeneous,
    dynamic_homogeneous,
    static_record,
    dynamic_record
};


//==============================================================================
// 5.  realization_of
//==============================================================================

// realization_of
//   trait: the DRealizationKind a table_shape backs onto - the pivot the
// builder reads to pick a concrete container for a computed shape.
// forward declarations
template<typename Shape>
struct realization_of;

template<std::size_t Height,
         typename... Cols>
struct realization_of<DTableShape<Height, Cols...>>
{
private:
    using shape_type = DTableShape<Height, Cols...>;

    static D_CONSTEXPR bool s = shape_type::static_height;
    static D_CONSTEXPR bool h = shape_type::is_homogeneous;

public:
    static D_CONSTEXPR DRealizationKind value =
        ( s ? ( h ? DRealizationKind::static_homogeneous
                  : DRealizationKind::static_record )
            : ( h ? DRealizationKind::dynamic_homogeneous
                  : DRealizationKind::dynamic_record ) );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// realization_of_v
//   value: shorthand for realization_of<Shape>::value.
template<typename Shape>
D_CONSTEXPR DRealizationKind realization_of_v = realization_of<Shape>::value;
#endif


//==============================================================================
// 6.  is_table_shape
//==============================================================================

NS_INTERNAL

    // is_table_shape_impl
    //   trait: primary (not a table_shape).
    template<typename Type>
    struct is_table_shape_impl : std::false_type
    {};

    // is_table_shape_impl<DTableShape<Height, Cols...>>
    //   trait: the `DTableShape<Height, Cols...>` case; it reports true.
    template<std::size_t Height,
             typename... Cols>
    struct is_table_shape_impl<DTableShape<Height, Cols...>> : std::true_type
    {};

NS_END  // internal

// is_table_shape
//   trait: true iff Type (after stripping cv/ref) is a table_shape.
template<typename Type>
struct is_table_shape
    : internal::is_table_shape_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_table_shape_v
//   value: shorthand for is_table_shape<Type>::value.
template<typename Type>
D_CONSTEXPR bool is_table_shape_v = is_table_shape<Type>::value;
#endif


//==============================================================================
// 7.  CONCEPTS (C++20 analogs)
//==============================================================================

#if D_INTERNAL_TABLE_CONCEPTS

// TableShape
//   concept: satisfied iff Type is a table_shape. Parallels is_table_shape_v.
template<typename Type>
concept TableShape = is_table_shape_v<Type>;

#endif  // D_INTERNAL_TABLE_CONCEPTS

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_SHAPE_HPP
