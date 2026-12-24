/*******************************************************************************
* djinterp [container]                                         table_builder.hpp
*
* The type DSL: a table declared as a C++ type and folded to its model.
*   The type DSL - the compile-time front end for declaring a table. A
* DTableBuilder<...> is a table written as a type: a list of declarators naming
* the axes (DColumns<> / DRows<>) and the cells (DRow<>, DCell<>, DMergedCell<>,
* DSplitCell<>), which this header folds into the table model - a table_shape
* (the domain I_T and the cell types tau_c) and a layout (the overlay Gamma) -
* whence a concrete container is realized. It is the compose leg of the prism
* (ch-parsing.tex) with C++ types, rather than text, as the surface; the text
* leg is table_parser, and both meet at the same model.
*   Every declarator is a type. A cell entry is a type, uniformly - so a row may
* mix a bare cell with a DMergedCell<> or a DSplitCell<> in one pack (a C++ pack
* cannot mix types and values, and the declarators must interleave freely). A
* compile-time value rides in a cell as a value-carrying type: val_t<V>,
* meta/carrier.hpp's value carrier, lifts an NTTP (C++17), and any other carrier
* / integral_constant / tag type serves as well. This keeps the whole surface at
* the C++11 baseline of table_shape.
*   A cell advances the column cursor by its span. This is the whole fold. A
* plain cell spans one column; a DMergedCell<R, C, V> spans C of them (and R
* rows). So
*       DRow<a, DMergedCell<1, 2, b>, w, x, y, z> // 1+2+1+1+1+1 = 7 columns
* is a row of a seven-column table, and a merge is registered at the cursor
* position it is declared at, its anchor - min_lex R_C, exactly as the formalism
* names a layout cell (containers.tex). A flat DRows<...> is walked the same way
* and wraps at the table's width, so the rows it holds are inferred, spans and
* all, rather than counted.
*   The independent axis is the first axis declarator: leading with DColumns<>
* declares the table column-wise (the ordinary reading, rows dependent), leading
* with DRows<> declares its transpose. Since a table is an indexed tuple, a
* transposed declaration is a pure re-reading of the same object - the
* coordinate swap tau_{r,c} <-> tau_{c,r} - so every declaration below has an
* inverse for free, with no second code path.
*   Rank. Each top-level DColumns<> group contributes one dimension and the cell
* data contributes the dependent one, so k = (column groups) + 1; the leading
* rank-2 case (one group) is fully folded here, and a multi-group declaration
* records its group structure and its flattened rank-2 view (the data spans the
* groups concatenated, as the width sum) pending the nested realization.
*   Portability. C++11 baseline, as table_shape / table_layout; val_t<> (the
* NTTP lift) is C++17.
*
* HOW TO USE
* ----------
*   Include it and declare a DTableBuilder of DColumns, DRows, DRow and DCell
* (with DMergedCell and DSplitCell for spans); it folds to a shape, a layout and
* a model.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_BUILDER (cfg_table.h) compiles this layer, and
* D_CFG_TABLE_DEFAULT_SHAPE sets the shape a short row makes; below C++11 it is
* empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table_builder.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DECLARATORS
    -----------
2.  type_list
    ---------
3.  CELL TRAITS
    -----------
4.  DECLARATOR CLASSIFICATION
    -------------------------
5.  TRANSPOSITION
    -------------
6.  THE FOLD
    --------
7.  COLUMN COLLECTION
    -----------------
8.  table_builder
    -------------
9.  DETECTION
    ---------
10. CONCEPTS (C++20 analogs)
    ------------------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_BUILDER_HPP
#define DJINTERP_CONTAINER_TABLE_BUILDER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
// config
#include "../../../config/cpp/container/table/cfg_table.h"  // D_INTERNAL_TABLE_BUILDER
// and empty, too, when D_CFG_TABLE_BUILDER compiles this layer out
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) &&                                     \
      (D_INTERNAL_TABLE_BUILDER) )

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple
#include <type_traits>  // std::integral_constant, std::true_type
// djinterp
#include "../../djinterp.hpp"      // framework root
#include "../../meta/carrier.hpp"  // val_t (the value cell)
#include "./table_shape.hpp"       // DTableShape, dynamic_extent,
                                   // realization_of
#include "./table_layout.hpp"  // DRegion, DTableLayout, layout_valid, DSplit
#include "./table_options.hpp"     // the strictness vocabulary (C++11) + the
                                   // option surface / pack partition (C++17)


NS_DJINTERP


//==============================================================================
// 1.  DECLARATORS
//==============================================================================
//   The DSL's vocabulary.  Each is an empty type - a declarator is read by the
// fold, never instantiated as an object.

// DColumns
//   type: one axis of the table, given by its cell types - the axis-typed
// reading tau_{r,c} = tau_c, of extent sizeof...(Types). Leading a
// declaration with DColumns<> makes the columns the INDEPENDENT axis (the
// ordinary reading). A second DColumns<> group adds a dimension (k = groups +
// 1).
template<typename... Types>
struct DColumns
{
    static D_CONSTEXPR std::size_t extent = sizeof...(Types);

    using types_type = std::tuple<Types...>;
};

// DRows
//   type: the transposed counterpart of DColumns<> when it LEADS a declaration
// (the rows become the independent axis); otherwise, a flat run of cell
// entries, wrapped at the table's width, so the individual rows are inferred
// - the "every four entries is a row" reading of a four-column table.
template<typename... Types>
struct DRows
{
    static D_CONSTEXPR std::size_t extent = sizeof...(Types);

    using types_type = std::tuple<Types...>;
};

// DRow
//   type: exactly one row of the table, given by its cell entries. An entry
// may be a bare cell type, a DCell<>, a DMergedCell<>, or a DSplitCell<>; the
// row's width is the sum of their column spans.
template<typename... Cells>
struct DRow
{
    static D_CONSTEXPR std::size_t count = sizeof...(Cells);
};

// DColumn
//   type: exactly one COLUMN of the table, given by its cell entries - the
// transpose of DRow<>, used to fill a declaration whose independent axis is the
// rows (one that leads with DRows<>).
template<typename... Cells>
struct DColumn
{
    static D_CONSTEXPR std::size_t count = sizeof...(Cells);
};

// DCell
//   type: one atomic cell holding Value - the trivial layout cell (Gamma_0,
// span 1x1). Superfluous inside a DRow<> (a bare entry is already a cell) and
// accepted for symmetry with the merged / split forms.
template<typename Value>
struct DCell
{
    using value_type = Value;
};

// DMergedCell
//   type: a cell spanning Rows x Cols atomic positions and holding one value
// (|R_C| > 1: layout-aware access returns Value for every covered position,
// which defers to the anchor - the position the merge is declared at).
template<std::size_t Rows,
         std::size_t Cols,
         typename    Value>
struct DMergedCell
{
    using value_type = Value;

    static D_CONSTEXPR std::size_t rows = Rows;
    static D_CONSTEXPR std::size_t cols = Cols;
};

// DSplitCell
//   type: a cell spanning Rows x Cols, refined into Pieces sub-cells whose
// contents are Content (typically a DRow<>). The refinement of a layout cell:
// its region is partitioned into finer pieces.
template<std::size_t Rows,
         std::size_t Cols,
         std::size_t Pieces,
         typename    Content>
struct DSplitCell
{
    using content_type = Content;

    static D_CONSTEXPR std::size_t rows   = Rows;
    static D_CONSTEXPR std::size_t cols   = Cols;
    static D_CONSTEXPR std::size_t pieces = Pieces;
};

//   A value cell is meta/carrier.hpp's val_t<V> (C++17): it lifts a
// compile-time VALUE into the type-level cell vocabulary, so a value cell reads
// as val_t<42> among the type cells, and val_t<42>::value is 42.  (This header
// once had its own val<V>, an integral_constant; that name is carrier.hpp's
// value-carrier OBJECT, and the two could not share a unit.)


//==============================================================================
// 2.  type_list
//==============================================================================

NS_INTERNAL

    // type_list
    //   type: the fold's accumulator - a bare list of types (the collected
    // merges, the collected column types). Kept local so the DSL's fold does
    // not drag in the full tuple algebra.
    template<typename... Types>
    struct type_list
    {
        static D_CONSTEXPR std::size_t size = sizeof...(Types);
    };

    // list_cat
    //   trait: concatenate two type_lists.
    // forward declarations
    template<typename A,
             typename B>
    struct list_cat;

    // list_cat<type_list<As...>, type_list<Bs...>>
    //   trait: the `type_list<As...>, type_list<Bs...>` case; it maps to
    // `type_list<As..., Bs...>`.
    template<typename... As,
             typename... Bs>
    struct list_cat<type_list<As...>, type_list<Bs...>>
    {
        using type = type_list<As..., Bs...>;
    };

    template<typename A,
             typename B>
    using list_cat_t = typename list_cat<A, B>::type;

    // list_to_layout
    //   trait: reinterpret a collected type_list of regions as a DTableLayout<>
    // (the fold accumulates a list; the model wants the cover).
    // forward declarations
    template<typename List>
    struct list_to_layout;

    // list_to_layout<type_list<Regions...>>
    //   trait: the `type_list<Regions...>` case; it maps to
    // `DTableLayout<Regions...>`.
    template<typename... Regions>
    struct list_to_layout<type_list<Regions...>>
    {
        using type = DTableLayout<Regions...>;
    };

    // list_to_shape
    //   trait: reinterpret a collected type_list of column types as a
    // table_shape of height Height.
    // forward declarations
    template<std::size_t Height,
             typename    List>
    struct list_to_shape;

    // list_to_shape<Height, type_list<Cols...>>
    //   trait: the `type_list<Cols...>` case; it maps to
    // `DTableShape<Height, Cols...>`.
    template<std::size_t Height,
             typename... Cols>
    struct list_to_shape<Height, type_list<Cols...>>
    {
        using type = DTableShape<Height, Cols...>;
    };

NS_END  // internal


//==============================================================================
// 3.  CELL TRAITS
//==============================================================================
//   How many atomic positions an entry spans.  The whole fold turns on this: a
// plain cell spans one column, a merged / split cell spans its declared box.

// cell_rows / cell_cols
//   traits: the row and column span of a cell entry. The primary treats any
// type as a plain 1x1 cell - so a bare entry (a value-carrying type, a tag, a
// val_t<>) needs no opt-in; the specializations give the merged / split forms
// their declared box.
template<typename Cell>
struct cell_rows : std::integral_constant<std::size_t, 1>
{};

template<typename Cell>
struct cell_cols : std::integral_constant<std::size_t, 1>
{};

template<std::size_t R,
         std::size_t C,
         typename    V>
struct cell_rows<DMergedCell<R, C, V>>
    : std::integral_constant<std::size_t, R>
{};

template<std::size_t R,
         std::size_t C,
         typename    V>
struct cell_cols<DMergedCell<R, C, V>>
    : std::integral_constant<std::size_t, C>
{};

template<std::size_t R,
         std::size_t C,
         std::size_t P,
         typename    Content>
struct cell_rows<DSplitCell<R, C, P, Content>>
    : std::integral_constant<std::size_t, R>
{};

template<std::size_t R,
         std::size_t C,
         std::size_t P,
         typename    Content>
struct cell_cols<DSplitCell<R, C, P, Content>>
    : std::integral_constant<std::size_t, C>
{};

// cell_value_t
//   type: the value a cell entry holds. A bare entry is its own value; DCell<>,
// DMergedCell<> unwrap to their Value. (A DSplitCell holds a refinement, not
// a single value, so it keeps its content type.)
template<typename Cell>
struct cell_value
{
    using type = Cell;
};

template<typename Value>
struct cell_value<DCell<Value>>
{
    using type = Value;
};

template<std::size_t R,
         std::size_t C,
         typename    V>
struct cell_value<DMergedCell<R, C, V>>
{
    using type = V;
};

// cell_value_t
//   type: the carrier of cell_value - its `::type`, for use where a type
// rather than a value is wanted.
template<typename Cell>
using cell_value_t = typename cell_value<Cell>::type;


//==============================================================================
// 4.  DECLARATOR CLASSIFICATION
//==============================================================================

NS_INTERNAL

    template<typename Type>
    struct is_columns_impl : std::false_type
    {};

    template<typename... Ts>
    struct is_columns_impl<DColumns<Ts...>> : std::true_type
    {};

    template<typename Type>
    struct is_rows_impl : std::false_type
    {};

    template<typename... Ts>
    struct is_rows_impl<DRows<Ts...>> : std::true_type
    {};

    template<typename Type>
    struct is_row_impl : std::false_type
    {};

    template<typename... Ts>
    struct is_row_impl<DRow<Ts...>> : std::true_type
    {};

NS_END  // internal

// is_columns / is_rows / is_row
//   traits: true iff Type is the named declarator.
template<typename Type>
struct is_columns : internal::is_columns_impl<clean_t<Type>>
{};

template<typename Type>
struct is_rows : internal::is_rows_impl<clean_t<Type>>
{};

template<typename Type>
struct is_row : internal::is_row_impl<clean_t<Type>>
{};

// DTableAxis
//   enum: which axis a declaration makes independent - read from its FIRST
// axis declarator. Leading with DColumns<> is the ordinary column-wise reading;
// leading with DRows<> declares the transpose.
enum class DTableAxis
{
    column_major,   // DColumns<> leads: the columns are the independent axis
    row_major       // DRows<> leads: the transpose reading
};


//==============================================================================
// 5.  TRANSPOSITION
//==============================================================================
//   The free symmetry.  A table is an indexed tuple, so exchanging its two
// coordinates is a pure RE-READING of the same object - there is no second
// table and no second fold. A declaration that leads with DRows<> is therefore
// NORMALIZED by transposing every declarator (DColumns<> <-> DRows<>, DRow<>
// <-> DColumn<>, and a spanning cell's box), which yields the equivalent
// column-wise declaration; the one fold then runs on that. This is what buys
// "every example may be declared inversely" for one price.

// transpose_decl
//   trait: the transpose of a declarator - the same declaration read with its
// coordinates exchanged. The primary leaves a bare cell entry alone (a value
// is orientation-free); the specializations swap each declarator with its
// opposite and each spanning cell's box.
template<typename Decl>
struct transpose_decl
{
    using type = Decl;
};

// transpose_decl<DColumns<Ts...>>
//   trait: the `DColumns<Ts...>` case; it maps to `DRows<Ts...>`.
template<typename... Ts>
struct transpose_decl<DColumns<Ts...>>
{
    using type = DRows<Ts...>;
};

// transpose_decl<DRows<Ts...>>
//   trait: the `DRows<Ts...>` case; it maps to `DColumns<Ts...>`.
template<typename... Ts>
struct transpose_decl<DRows<Ts...>>
{
    using type = DColumns<Ts...>;
};

// a line of cells and its opposite (its entries transpose with it)
// transpose_decl<DRow<Cells...>>
//   trait: the `DRow<Cells...>` case; it maps to `DColumn<typename
// transpose_decl<Cells>::type...>`.
template<typename... Cells>
struct transpose_decl<DRow<Cells...>>
{
    using type = DColumn<typename transpose_decl<Cells>::type...>;
};

template<typename... Cells>
struct transpose_decl<DColumn<Cells...>>
{
    using type = DRow<typename transpose_decl<Cells>::type...>;
};

template<std::size_t R,
         std::size_t C,
         typename    V>
struct transpose_decl<DMergedCell<R, C, V>>
{
    using type = DMergedCell<C, R, V>;
};

template<std::size_t R,
         std::size_t C,
         std::size_t P,
         typename    Content>
struct transpose_decl<DSplitCell<R, C, P, Content>>
{
    using type = DSplitCell<C, R, P,
                            typename transpose_decl<Content>::type>;
};

// transpose_decl_t
//   type: shorthand for transpose_decl<Decl>::type.
template<typename Decl>
using transpose_decl_t = typename transpose_decl<Decl>::type;


//==============================================================================
// 6.  THE FOLD
//==============================================================================
//   The span walk. Every cell entry advances a column cursor by its column span
// and, when it covers more than one atomic position, registers a region at the
// cursor - its anchor. A DRow<> walks its entries once; a flat DRows<> walks
// and WRAPS at the table's width, inferring the rows it holds.

NS_INTERNAL

    // span_sum
    //   trait: the total column span of a pack of cell entries - a row's width.
    template<typename...>
    struct span_sum : std::integral_constant<std::size_t, 0>
    {};

    template<typename    E0,
             typename... Es>
    struct span_sum<E0, Es...>
        : std::integral_constant<std::size_t,
            (cell_cols<E0>::value + span_sum<Es...>::value)>
    {};

    // row_merges
    //   trait: walk one row's entries from column Col, collecting a region
    // for every entry that covers more than one atomic position. The region's
    // anchor is the cursor at which the entry is declared.
    template<std::size_t Row,
             std::size_t Col,
             typename... Entries>
    struct row_merges
    {
        using type = type_list<>;
    };

    template<std::size_t Row,
             std::size_t Col,
             typename    E0,
             typename... Es>
    struct row_merges<Row, Col, E0, Es...>
    {
    private:
        static D_CONSTEXPR std::size_t r = cell_rows<E0>::value;
        static D_CONSTEXPR std::size_t c = cell_cols<E0>::value;

        // a spanning entry registers a layout cell; a 1x1 entry does not
        using here =
            typename std::conditional<((r * c) > 1),
                type_list<DRegion<Row, Col, r, c>>,
                type_list<>
            >::type;

        using rest = typename row_merges<Row, Col + c, Es...>::type;

    public:
        using type = list_cat_t<here, rest>;
    };

    // flat_walk
    //   trait: walk a flat run of entries from (Row, Col), wrapping at
    // Width. Yields the collected merges and the row cursor the run ends at
    // - the inference that turns a flat DRows<> into rows.
    template<std::size_t Width,
             std::size_t Row,
             std::size_t Col,
             typename... Entries>
    struct flat_walk
    {
        using merges = type_list<>;

        // a partially-filled row still counts as a row
        static D_CONSTEXPR std::size_t end_row = (Col == 0) ? Row : (Row + 1);
        static D_CONSTEXPR std::size_t end_col = 0;
    };

    template<std::size_t Width,
             std::size_t Row,
             std::size_t Col,
             typename    E0,
             typename... Es>
    struct flat_walk<Width, Row, Col, E0, Es...>
    {
    private:
        static D_CONSTEXPR std::size_t r = cell_rows<E0>::value;
        static D_CONSTEXPR std::size_t c = cell_cols<E0>::value;

        using here =
            typename std::conditional<((r * c) > 1),
                type_list<DRegion<Row, Col, r, c>>,
                type_list<>
            >::type;

        // advance, wrapping to the next row at the width
        static D_CONSTEXPR std::size_t next_col_raw = Col + c;
        static D_CONSTEXPR bool        wraps        = (next_col_raw >= Width);

        static D_CONSTEXPR std::size_t next_row = wraps ? (Row + 1) : Row;
        static D_CONSTEXPR std::size_t next_col = wraps ? 0 : next_col_raw;

        using rest = flat_walk<Width, next_row, next_col, Es...>;

    public:
        using merges = list_cat_t<here, typename rest::merges>;

        static D_CONSTEXPR std::size_t end_row = rest::end_row;
        static D_CONSTEXPR std::size_t end_col = rest::end_col;
    };

    // decl_walk
    //   trait: walk the DATA declarators (DRow<> / DRows<>) in order from row
    // Row, collecting every merge and the final height. Non-data declarators
    // (the axis groups) are skipped - they shape the table, they do not fill
    // it.
    template<std::size_t Width,
             std::size_t Row,
             typename... Decls>
    struct decl_walk
    {
        using merges = type_list<>;

        static D_CONSTEXPR std::size_t end_row = Row;
    };

    // decl_walk: a DRow<> - exactly one row, walked from column 0.
    template<std::size_t Width,
             std::size_t Row,
             typename... Cells,
             typename... Rest>
    struct decl_walk<Width, Row, DRow<Cells...>, Rest...>
    {
    private:
        using here = typename row_merges<Row, 0, Cells...>::type;
        using rest = decl_walk<Width, Row + 1, Rest...>;

    public:
        using merges = list_cat_t<here, typename rest::merges>;

        static D_CONSTEXPR std::size_t end_row = rest::end_row;
    };

    // decl_walk: a DRows<> - a flat run, wrapped at the width.
    template<std::size_t Width,
             std::size_t Row,
             typename... Cells,
             typename... Rest>
    struct decl_walk<Width, Row, DRows<Cells...>, Rest...>
    {
    private:
        using walk = flat_walk<Width, Row, 0, Cells...>;
        using rest = decl_walk<Width, walk::end_row, Rest...>;

    public:
        using merges = list_cat_t<typename walk::merges, typename rest::merges>;

        static D_CONSTEXPR std::size_t end_row = rest::end_row;
    };

    // decl_walk: anything else (a DColumns<> group, an option) - skipped.
    template<std::size_t Width,
             std::size_t Row,
             typename    D0,
             typename... Rest>
    struct decl_walk<Width, Row, D0, Rest...>
        : decl_walk<Width, Row, Rest...>
    {};

NS_END  // internal


//==============================================================================
// 7.  COLUMN COLLECTION
//==============================================================================
//   The column types, gathered across every top-level axis group.  A rank-2
// declaration has one group and the collection is simply its types; a
// multi-group declaration concatenates them - the flattened rank-2 view of the
// rank-k table, which is exactly what the data rows span (a 3-group + 4-group
// declaration is filled by seven-column rows).

NS_INTERNAL

    // collect_columns
    //   trait: the concatenated column types of every DColumns<> (or leading
    // DRows<>) group among the declarators, in declaration order.
    template<typename... Decls>
    struct collect_columns
    {
        using type = type_list<>;
    };

    // collect_columns<DColumns<Ts...>, Rest...>
    //   trait: the `DColumns<Ts...>` case; it maps to
    // `list_cat_t<type_list<Ts...>, typename
    // collect_columns<Rest...>::type>`.
    template<typename... Ts,
             typename... Rest>
    struct collect_columns<DColumns<Ts...>, Rest...>
    {
        using type = list_cat_t<type_list<Ts...>,
                                typename collect_columns<Rest...>::type>;
    };

    template<typename    D0,
             typename... Rest>
    struct collect_columns<D0, Rest...>
        : collect_columns<Rest...>
    {};

    // count_groups
    //   trait: the number of top-level DColumns<> groups - the dimension count
    // is this plus one (the dependent data axis).
    template<typename... Decls>
    struct count_groups : std::integral_constant<std::size_t, 0>
    {};

    template<typename... Ts,
             typename... Rest>
    struct count_groups<DColumns<Ts...>, Rest...>
        : std::integral_constant<std::size_t,
            (1 + count_groups<Rest...>::value)>
    {};

    template<typename    D0,
             typename... Rest>
    struct count_groups<D0, Rest...>
        : count_groups<Rest...>
    {};

    // has_data
    //   trait: whether any DRow<> / DRows<> declarator is present (an empty
    // typed table declares a shape and no contents).
    template<typename... Decls>
    struct has_data : std::false_type
    {};

    // has_data<DRow<Cs...>, Rest...>
    //   trait: the `DRow<Cs...>` case; it reports true.
    template<typename... Cs,
             typename... Rest>
    struct has_data<DRow<Cs...>, Rest...> : std::true_type
    {};

    // has_data<DRows<Cs...>, Rest...>
    //   trait: the `DRows<Cs...>` case; it reports true.
    template<typename... Cs,
             typename... Rest>
    struct has_data<DRows<Cs...>, Rest...> : std::true_type
    {};

    template<typename    D0,
             typename... Rest>
    struct has_data<D0, Rest...> : has_data<Rest...>
    {};

    // leading_axis
    //   trait: the axis the FIRST axis declarator makes independent. A leading
    // DColumns<> is the ordinary column-wise reading; a leading DRows<> is the
    // transpose. With no axis declarator at all, column-major is assumed.
    template<typename... Decls>
    struct leading_axis
        : std::integral_constant<DTableAxis, DTableAxis::column_major>
    {};

    // leading_axis<DColumns<Ts...>, Rest...>
    //   trait: the `DColumns<Ts...>` case; it reports
    // `DTableAxis::column_major`.
    template<typename... Ts,
             typename... Rest>
    struct leading_axis<DColumns<Ts...>, Rest...>
        : std::integral_constant<DTableAxis, DTableAxis::column_major>
    {};

    // leading_axis<DRows<Ts...>, Rest...>
    //   trait: the `DRows<Ts...>` case; it reports `DTableAxis::row_major`.
    template<typename... Ts,
             typename... Rest>
    struct leading_axis<DRows<Ts...>, Rest...>
        : std::integral_constant<DTableAxis, DTableAxis::row_major>
    {};

    template<typename    D0,
             typename... Rest>
    struct leading_axis<D0, Rest...>
        : leading_axis<Rest...>
    {};

    // row_width_ok
    //   function: whether a row of _actual columns fits a table of _required
    // columns under _s - the cell_count strictness, applied. exact demands a
    // one-to-one match; truncate tolerates a surplus (it is dropped); pad
    // tolerates a shortfall (it is filled); lenient tolerates either.
    D_CONSTEXPR inline
    bool
    row_width_ok(
        DTableStrictness _s,
        std::size_t      _actual,
        std::size_t      _required
    )
    {
        return ( (_s == DTableStrictness::exact)    ? (_actual == _required)
               : (_s == DTableStrictness::truncate) ? (_actual >= _required)
               : (_s == DTableStrictness::pad)      ? (_actual <= _required)
               :                                      true );
    }

    // flat_span_ok
    //   function: whether a flat run of _total cells fills whole rows of
    // _required columns under _s. A zero-width table admits no cells at all;
    // otherwise exact demands a whole number of rows and the tolerant grades
    // accept the partial last row they are named for.
    D_CONSTEXPR inline
    bool
    flat_span_ok(
        DTableStrictness _s,
        std::size_t      _total,
        std::size_t      _required
    )
    {
        return ( (_required == 0)                ? (_total == 0)
               : (_s == DTableStrictness::exact) ? ((_total % _required) == 0)
               :                                   true );
    }

    // check_decl_widths
    //   trait: every data declarator fits the table's width under S. A DRow<>
    // is checked against the width directly; a flat DRows<> against whole rows.
    // Non-data declarators are skipped.
    template<DTableStrictness S,
             std::size_t      Width,
             typename...      Decls>
    struct check_decl_widths : std::true_type
    {};

    // check_decl_widths<S, Width, DRow<Cells...>, Rest...>
    //   trait: the `DRow<Cells...>` case; it reports whether the row fits
    // Width and the rest of the declarations do too.
    template<DTableStrictness S,
             std::size_t      Width,
             typename...      Cells,
             typename...      Rest>
    struct check_decl_widths<S, Width, DRow<Cells...>, Rest...>
        : std::integral_constant<bool,
            ( row_width_ok(S, span_sum<Cells...>::value, Width) &&
              check_decl_widths<S, Width, Rest...>::value )>
    {};

    // check_decl_widths<S, Width, DRows<Cells...>, Rest...>
    //   trait: the `DRows<Cells...>` case; it reports whether the flat span
    // fits Width and the rest of the declarations do too.
    template<DTableStrictness S,
             std::size_t      Width,
             typename...      Cells,
             typename...      Rest>
    struct check_decl_widths<S, Width, DRows<Cells...>, Rest...>
        : std::integral_constant<bool,
            ( flat_span_ok(S, span_sum<Cells...>::value, Width) &&
              check_decl_widths<S, Width, Rest...>::value )>
    {};

    template<DTableStrictness S,
             std::size_t      Width,
             typename         D0,
             typename...      Rest>
    struct check_decl_widths<S, Width, D0, Rest...>
        : check_decl_widths<S, Width, Rest...>
    {};

    // normalize_decls
    //   trait: the declaration in its canonical column-wise form - as written
    // when it already leads with DColumns<>, transposed when it leads with
    // DRows<>. Yields a type_list so the fold has a single entry point.
    template<bool        Transpose,
             typename... Decls>
    struct normalize_decls
    {
        using type = type_list<Decls...>;
    };

    template<typename... Decls>
    struct normalize_decls<true, Decls...>
    {
        using type = type_list<transpose_decl_t<Decls>...>;
    };

    // builder_model
    //   trait: THE FOLD, over an already-normalized declaration. Gathers the
    // column types, walks the data for the height and the merges, and
    // assembles the shape and the cover. Everything table_builder exposes is
    // read from here, so the transposed and untransposed declarations share
    // one engine.
    // forward declarations
    template<typename NormalizedList>
    struct builder_model;

    template<typename... Decls>
    struct builder_model<type_list<Decls...>>
    {
        // the column types, concatenated across the axis groups
        using column_list = typename collect_columns<Decls...>::type;

        static D_CONSTEXPR std::size_t width = column_list::size;

        // the span walk over the data declarators
        using walk = decl_walk<width, 0, Decls...>;

        static D_CONSTEXPR std::size_t height = walk::end_row;

        using merge_list = typename walk::merges;

        static D_CONSTEXPR std::size_t group_count =
            count_groups<Decls...>::value;

        static D_CONSTEXPR bool declares_data = has_data<Decls...>::value;

        using shape_type  = typename list_to_shape<height, column_list>::type;
        using layout_type = typename list_to_layout<merge_list>::type;

        // widths_conform - whether every data declarator fits the width under
        // a given cell_count strictness. A member template so the grade is
        // read once, by table_builder, from the option pack.
        template<DTableStrictness S>
        struct widths_conform
            : check_decl_widths<S, width, Decls...>
        {};
    };

NS_END  // internal


//==============================================================================
// 8.  table_builder
//==============================================================================

// DTableBuilder
//   type: a table declared as a type. Reads its declarators, folds them into a
// shape and a layout, and exposes the model the realization consumes.
//
//   Decls...: the declarators, in order -
//     DColumns<...> an axis group (its types are the column types)
//     DRows<...> a flat run of cell entries (wrapped at the width), or,
//                       when it LEADS, the transposed axis declarator
//     DRow<...> exactly one row of cell entries
//   with DMergedCell<> / DSplitCell<> / DCell<> / bare types as the entries.
// Example (a 3-column table, one row, with a two-column merge):
//   using t = DTableBuilder<DColumns<int, int, int>,
//                           DRow<val_t<1>, DMergedCell<1, 2, val_t<2>>>>;
//   static_assert(t::width == 3, "");
//   static_assert(t::height == 1, "");
//   static_assert(t::has_merges, "");
template<typename... Decls>
struct DTableBuilder
{
private:
    // the declaration as WRITTEN, then NORMALIZED: a row-major declaration is
    // transposed into the equivalent column-wise one, and the single fold runs
    // on that (section 5).
    static D_CONSTEXPR DTableAxis declared_axis_ =
        internal::leading_axis<Decls...>::value;

    using normalized_ =
        typename internal::normalize_decls<
            (declared_axis_ == DTableAxis::row_major), Decls...>::type;

    using model_ = internal::builder_model<normalized_>;

public:
    // --- the option surface ---
    //
    //   A declaration may interleave OPTIONS among its declarators. They come
    // in two vocabularies that cannot share a set (DOptionSet resolves keys
    // with == and so takes one key_type per set), so the pack is PARTITIONED:
    // the table policies here, the universal container axes there. Following
    // the framework's own degradation (DOptionsContainerBase,
    // container_options.hpp), the surface is C++17; below it the fold still
    // runs, at the default grades.

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // table_options_type - the table policies declared in the pack.
    using table_options_type = select_table_options_t<Decls...>;

    // axis_options_type - the container axis positions declared in the pack,
    // read with container_axis_value_v and honoured by the realization.
    using axis_options_type = select_axis_options_t<Decls...>;

    // cell_count_strictness - how strictly a row's width must match the
    // declared columns (the cell_count policy, or its default).
    static D_CONSTEXPR DTableStrictness cell_count_strictness =
        cell_count_of<table_options_type>;

    // shape_strictness - which domain shapes the declaration admits. Read,
    // and not yet consulted: the cell count alone admits a row, and shape
    // will decide what an admitted short row becomes (cfg_table.h, at
    // D_CFG_TABLE_DEFAULT_SHAPE).
    static D_CONSTEXPR DShapePolicy shape_strictness =
        shape_of<table_options_type>;
#else
    // pre-C++17: no option surface; the fold runs at the default grades,
    // which cfg_table.h resolves (table_options.hpp, section 2).
    static D_CONSTEXPR DTableStrictness cell_count_strictness =
        default_cell_count;

    static D_CONSTEXPR DShapePolicy shape_strictness =
        default_shape;
#endif

    // --- the declaration, read back ---

    // independent_axis - which axis the declaration LEADS with. Leading with
    // DColumns<> is the ordinary reading; leading with DRows<> declares the
    // transpose, and the canonical model below is that transpose (a row-typed
    // table is a column-typed one read the other way).
    static D_CONSTEXPR DTableAxis independent_axis = declared_axis_;

    // normalized_decls_type - the declaration after normalization: as written
    // for a column-major declaration, transposed for a row-major one.
    using normalized_decls_type = normalized_;

    // group_count / rank - each top-level axis group is a dimension, and the
    // cell data is the dependent one: k = groups + 1.
    static D_CONSTEXPR std::size_t group_count = model_::group_count;

    static D_CONSTEXPR std::size_t rank = (group_count + 1);

    // is_rank_2 - whether the declaration is the leading rank-2 case (one
    // axis group), which realizes directly onto the table containers.
    static D_CONSTEXPR bool is_rank_2 = (group_count <= 1);

    // --- the folded extents (CANONICAL: the column-wise reading) ---

    // width - the columns the canonical table spans (the group widths,
    // summed: the flattened rank-2 view a rank-k declaration's rows fill).
    static D_CONSTEXPR std::size_t width = model_::width;

    // height - the rows the data declarators fill, INFERRED: each DRow<> is one
    // row, and a flat DRows<> is walked and wrapped at the width, spans
    // included.
    static D_CONSTEXPR std::size_t height = model_::height;

    // declared_width / declared_height - the extents as LITERALLY written.
    // They are the canonical pair for a column-major declaration and the
    // swapped pair for a row-major one, the two being transposes of one table.
    static D_CONSTEXPR std::size_t declared_width =
        (declared_axis_ == DTableAxis::row_major) ? height : width;

    static D_CONSTEXPR std::size_t declared_height =
        (declared_axis_ == DTableAxis::row_major) ? width : height;

    // declares_data - whether any cells were declared (an empty typed table
    // declares a shape alone).
    static D_CONSTEXPR bool declares_data = model_::declares_data;

    // --- the model ---

    // shape_type - the folded table_shape: the domain and the cell types, in
    // the canonical column-wise reading.
    using shape_type = typename model_::shape_type;

    // layout_type - the folded cover Gamma: the declared merges, with
    // singletons implied on the rest.
    using layout_type = typename model_::layout_type;

    // columns_type - the column types as a tuple (the row-record type of a
    // heterogeneous realization).
    using columns_type = typename shape_type::columns_type;

    // --- read-through queries ---

    // is_homogeneous - whether one cell type serves every column.
    static D_CONSTEXPR bool is_homogeneous = shape_type::is_homogeneous;

    // element_type - the common cell type when homogeneous.
    using element_type = typename shape_type::element_type;

    // has_merges - whether the declaration wears a non-trivial layout.
    static D_CONSTEXPR bool has_merges  = layout_type::has_merges;

    static D_CONSTEXPR std::size_t merge_count = layout_type::merge_count;

    // realization - the container family the shape backs onto.
    static D_CONSTEXPR DRealizationKind realization =
        realization_of<shape_type>::value;

    // owner_of - the layout cell owning atomic position (R, C): a declared
    // merge covering it, or the singleton there.
    template<std::size_t R,
             std::size_t C>
    using owner_of = typename layout_type::template owner_of<R, C>;

    // --- conformance ---

    // widths_conform - whether every data declarator fits the table's width
    // under the declared cell_count strictness. Exact (the default) demands a
    // one-to-one match; truncate / pad / lenient relax it in the named
    // direction.
    static D_CONSTEXPR bool widths_conform =
        model_::template widths_conform<cell_count_strictness>::value;

    static_assert(widths_conform,
        "table_builder: a row does not fit the declared columns.  Its cells' "
        "spans must sum to the table's width (a merged / split cell counts for "
        "the whole box it spans), and a flat rows<> must fill whole rows.  "
        "Relax this with a cell_count option - truncate_counts (drop a "
        "surplus), pad_counts (fill a shortfall), or lenient_counts (either).");

    // layout_conforms - whether the declared merges form a valid cover of the
    // folded extents (in bounds, pairwise disjoint).
    static D_CONSTEXPR bool layout_conforms =
        layout_valid<layout_type, height, width>::value;

    static_assert(layout_conforms,
        "table_builder: the declared merged / split cells do not form a valid "
        "cover - a spanning cell runs past the table's extents, or two of them "
        "overlap.  A layout cell's region must lie within the table and no two "
        "may share an atomic position.");
};


//==============================================================================
// 9.  DETECTION
//==============================================================================

NS_INTERNAL

    template<typename Type>
    struct is_table_builder_impl : std::false_type
    {};

    template<typename... Decls>
    struct is_table_builder_impl<DTableBuilder<Decls...>> : std::true_type
    {};

NS_END  // internal

// is_table_builder
//   trait: true iff Type (after stripping cv/ref) is a table_builder.
template<typename Type>
struct is_table_builder
    : internal::is_table_builder_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_table_builder_v
//   value: shorthand for is_table_builder<Type>::value.
template<typename Type>
D_CONSTEXPR bool is_table_builder_v = is_table_builder<Type>::value;
#endif


//==============================================================================
// 10.  CONCEPTS (C++20 analogs)
//==============================================================================

#if D_INTERNAL_TABLE_CONCEPTS

// TableBuilder
//   concept: satisfied iff Type is a table_builder.
template<typename Type>
concept TableBuilder = is_table_builder_v<Type>;

#endif  // D_INTERNAL_TABLE_CONCEPTS

NS_END  // djinterp

#endif  // floor, for now; D_CFG_TABLE_BUILDER


#endif  // DJINTERP_CONTAINER_TABLE_BUILDER_HPP
