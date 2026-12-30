/*******************************************************************************
* djinterp [container]                                    table_parity_tests.cpp
*
*   C's table against C++'s. A random script of rows and columns put in, taken
* out and exchanged is run on a dj_table and a DTable, which name the same
* failures by the same dj_table_status, and after every step the status, the
* shape and the cells are compared.
*   C's covers, whose merged cells are values where C++'s are types, are held to
* a grid on which every position is painted with the cell it belongs to. C's
* restriction bundles are held to what containers.tex says each of them means.
*   In DTest's C face, built at C++14, C++17 and C++23.
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/table_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <algorithm>         // std::swap_ranges, std::fill
#include <cstddef>           // std::size_t
#include <cstdio>            // std::printf
#include <cstdlib>           // std::realloc, std::free
#include <initializer_list>  // std::initializer_list
#include <random>            // std::mt19937
#include <vector>            // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/table/table.h"  // dj_table
#include "../../../../../inc/djinterp/c/container/table/table_overlay.h"  // dj_table_overlay
#include "../../../../../inc/djinterp/cpp/container/table/table.hpp"  // DTable
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_TESTING

namespace
{
    using cells     = std::vector<int>;
    using cpp_table = DTable<int>;

    // DRandom
    //   struct: what the scripts draw their numbers from.
    struct DRandom
    {
        std::mt19937 source;

        // below
        //   method: a random number from 0 up to, not including, the count.
        std::size_t below(
            std::size_t _count
        )
        {
            return static_cast<std::size_t>(source() % _count);
        }

        // some
        //   so many cells
        cells some(
            std::size_t _count
        )
        {
            cells out;

            for (std::size_t i = 0; i < _count; ++i)
            {
                out.push_back(static_cast<int>(below(100u)));
            }

            return out;
        }
    };

    // pool
    //   struct: an allocator's context: how often it is to grant what it is
    // asked, and what it has out.
    struct pool
    {
        int grants;
        int blocks;
    };

    // pool_reallocate
    //   function: a block, while the pool has a grant left; what is out is
    // counted.
    void*
    pool_reallocate(
        void*       _context,
        void*       _block,
        std::size_t _old_size,
        std::size_t _new_size
    )
    {
        pool* const from = static_cast<pool*>(_context);

        static_cast<void>(_old_size);

        if (from->grants == 0)
        {
            return D_NULLPTR;
        }

        --from->grants;
        from->blocks += (_block) ? 0 : 1;

        return std::realloc(_block,
                            _new_size);
    }

    // pool_release
    //   function: frees a block, and counts it back.
    void
    pool_release(
        void*       _context,
        void*       _block,
        std::size_t _size
    )
    {
        static_cast<void>(_size);
        static_cast<pool*>(_context)->blocks -= (_block) ? 1 : 0;
        std::free(_block);

        return;
    }

    // c_cells
    //   function: what a table of C's holds, row by row.
    cells
    c_cells(
        const struct dj_table& _table
    )
    {
        cells out;

        for (std::size_t r = 0; r < _table.extent[0]; ++r)
        {
            for (std::size_t c = 0; c < _table.extent[1]; ++c)
            {
                int cell = -1;

                d_table_get(&_table,
                            r,
                            c,
                            &cell);
                out.push_back(cell);
            }
        }

        return out;
    }

    // with_list
    //   function: calls something with cells as an initializer list, which is
    // how DTable takes a row or a column to insert. At most five.
    template<typename Call>
    int
    with_list(
        const cells& _cells,
        Call         _call
    )
    {
        const auto status = [](const cpp_table::void_result& _result)
        {
            return (_result) ? static_cast<int>(D_TABLE_STATUS_OK)
                             : static_cast<int>(_result.error());
        };
        const cells& x = _cells;

        switch (_cells.size())
        {
            case 0:  return status(_call({}));
            case 1:  return status(_call({ x[0] }));
            case 2:  return status(_call({ x[0], x[1] }));
            case 3:  return status(_call({ x[0], x[1], x[2] }));
            case 4:  return status(_call({ x[0], x[1], x[2], x[3] }));
            default: return status(_call({ x[0], x[1], x[2], x[3], x[4] }));
        }
    }

    // status_of
    //   function: the status one of C++'s results carries.
    int
    status_of(
        const cpp_table::void_result& _result
    )
    {
        return (_result) ? static_cast<int>(D_TABLE_STATUS_OK)
                         : static_cast<int>(_result.error());
    }

    // table_script
    //   function: one random script on both tables; whether they agreed
    // throughout.
    bool
    table_script(
        unsigned _seed
    )
    {
        DRandom               random = { std::mt19937(_seed) };
        pool                  from   = { -1, 0 };
        struct dj_table_alloc alloc  = { pool_reallocate, pool_release, &from };
        struct dj_table       c      = d_table_empty_of(0u,
                                                        sizeof(int));
        cpp_table             cpp;
        bool                  ok     = true;

        for (unsigned step = 0;
             ( (ok) &&
               (step < 150u) );
             ++step)
        {
            const std::size_t rows  = cpp.rows();
            const std::size_t cols  = cpp.cols();
            const std::size_t row   = random.below(rows + 2u);
            const std::size_t col   = random.below(cols + 2u);
            const int         value = static_cast<int>(random.below(100u));

            // a row or a column of the length asked, or now and then another
            const cells across = random.some(
                (random.below(8u) == 0u) ? random.below(6u)
                                         : std::min<std::size_t>(cols,
                                                                 5u));
            const cells down   = random.some(
                (random.below(8u) == 0u) ? random.below(6u)
                                         : std::min<std::size_t>(rows,
                                                                 5u));
            const char* call = "";
            int         a    = D_TABLE_STATUS_OK;
            int         b    = D_TABLE_STATUS_OK;

            // kept to what an initializer list is written for above
            if ( (rows > 5u) ||
                 (cols > 5u) )
            {
                a  = d_table_resize(&c,
                                    random.below(5u),
                                    random.below(5u),
                                    &value,
                                    &alloc);
                b  = status_of(cpp.resize(c.extent[0],
                                          c.extent[1],
                                          value));
                ok = ( (a == b) &&
                       (c_cells(c) == cells(cpp.begin(),
                                            cpp.end())) );
                continue;
            }

            switch (random.below(15u))
            {
                case 0:
                    call = "push_row";
                    a    = d_table_push_row(&c,
                                            across.data(),
                                            across.size(),
                                            &alloc);
                    b    = status_of(cpp.push_row(across.begin(),
                                                  across.end()));
                    break;
                case 1:
                {
                    // a row of its own once more, before another
                    if ( (rows == 0u) ||
                         (cols == 0u) )
                    {
                        continue;
                    }

                    const std::size_t mine = random.below(rows);
                    const std::size_t at   = random.below(rows + 1u);
                    const cells       same(cpp.data() + (mine * cols),
                                           cpp.data() + ((mine + 1u) * cols));

                    call = "insert_row, of itself";
                    a    = d_table_insert_row(&c,
                                              at,
                                              d_table_row(&c,
                                                          mine),
                                              cols,
                                              &alloc);
                    b    = with_list(same,
                                     [&cpp, at](std::initializer_list<int> _row)
                                     {
                                         return cpp.insert_row(at,
                                                               _row);
                                     });
                    break;
                }
                case 2: case 3:
                    call = "insert_row";
                    a    = d_table_insert_row(&c,
                                              row,
                                              across.data(),
                                              across.size(),
                                              &alloc);
                    b    =
                        with_list(across,
                                  [&cpp, row](std::initializer_list<int> _row)
                                  {
                                      return cpp.insert_row(row,
                                                            _row);
                                  });
                    break;
                case 4:
                    call = "erase_row";
                    a    = d_table_erase_row(&c,
                                             row);
                    b    = status_of(cpp.erase_row(row));
                    break;
                case 5:
                    // C++'s says nothing of a table without rows
                    call = "pop_row";
                    a    = d_table_pop_row(&c);
                    b    = (rows == 0u) ? D_TABLE_STATUS_DOMAIN
                                        : D_TABLE_STATUS_OK;
                    cpp.pop_row();
                    break;
                case 6: case 7:
                    call = "insert_column";
                    a    = d_table_insert_column(&c,
                                                 col,
                                                 down.data(),
                                                 down.size(),
                                                 &alloc);
                    b    = with_list(
                               down,
                               [&cpp, col](std::initializer_list<int> _column)
                               {
                                   return cpp.insert_column(col,
                                                            _column);
                               });
                    break;
                case 8:
                    call = "erase_column";
                    a    = d_table_erase_column(&c,
                                                col);
                    b    = status_of(cpp.erase_column(col));
                    break;
                case 9:
                {
                    const std::size_t new_rows = random.below(6u);
                    const std::size_t new_cols = random.below(6u);

                    call = "resize";
                    a    = d_table_resize(&c,
                                          new_rows,
                                          new_cols,
                                          &value,
                                          &alloc);
                    b    = status_of(cpp.resize(new_rows,
                                                new_cols,
                                                value));
                    break;
                }
                case 10:
                    call = "fill";
                    a    = d_table_fill(&c,
                                        &value);
                    cpp.fill(value);
                    break;
                case 11:
                {
                    // C++'s has no such call: its rows are ranges
                    const std::size_t other   = random.below(rows + 1u);
                    int               scratch[8];  // filled before it is read

                    call = "swap_rows";
                    a    = d_table_swap_rows(&c,
                                             row,
                                             other,
                                             (random.below(2u) == 0u)
                                             ? scratch
                                             : D_NULLPTR);
                    b    = ( (row < rows) &&
                             (other < rows) )
                               ? D_TABLE_STATUS_OK
                               : D_TABLE_STATUS_DOMAIN;

                    if ( (b == D_TABLE_STATUS_OK) &&
                         (row != other) )
                    {
                        std::swap_ranges(cpp.data() + (row * cols),
                                         cpp.data() + ((row + 1u) * cols),
                                         cpp.data() + (other * cols));
                    }

                    break;
                }
                case 12:
                    call = "set";
                    a    = d_table_set(&c,
                                       row,
                                       col,
                                       &value);
                    b    = ( (row < rows) &&
                             (col < cols) )
                               ? D_TABLE_STATUS_OK
                               : D_TABLE_STATUS_DOMAIN;

                    if (b == D_TABLE_STATUS_OK)
                    {
                        cpp.data()[(row * cols) + col] = value;
                    }

                    break;
                case 13:
                    call = "reserve_rows";
                    a    = d_table_reserve_rows(&c,
                                                rows + 3u,
                                                &alloc);
                    b    = status_of(cpp.reserve_rows(rows + 3u));
                    ok   = ( (a != D_TABLE_STATUS_OK)  ||
                             (cols == 0u)              ||
                             (d_table_row_capacity(&c) >= rows + 3u) );
                    break;
                default:
                    if (random.below(4u) == 0u)
                    {
                        // both drop every row, but C's keeps the width, and
                        // C++'s doesn't: tests_table_parity_clear
                        call = "clear";
                        d_table_clear(&c);
                        cpp.clear();
                        b = status_of(cpp.resize(0u,
                                                 cols));
                    }

                    break;
            }

            if ( (!ok)                           ||
                 (a != b)                        ||
                 (c.extent[0] != cpp.rows())     ||
                 (c.extent[1] != cpp.cols())     ||
                 (!d_table_holds_invariant(&c))  ||
                 (c_cells(c) != cells(cpp.begin(),
                                      cpp.end())) )
            {
                std::printf("  seed %u, step %u: %s on %lux%lu gave %d and %d, "
                            "%lux%lu and %lux%lu\n",
                            _seed,
                            step,
                            call,
                            static_cast<unsigned long>(rows),
                            static_cast<unsigned long>(cols),
                            a,
                            b,
                            static_cast<unsigned long>(c.extent[0]),
                            static_cast<unsigned long>(c.extent[1]),
                            static_cast<unsigned long>(cpp.rows()),
                            static_cast<unsigned long>(cpp.cols()));
                ok = false;
            }
        }

        d_table_release(&c,
                        &alloc);

        return ( (ok) &&
                 (from.blocks == 0) );
    }

    // refused_script
    //   function: the same calls on a table that is refused memory, or has a
    // buffer it can't grow; whether each that failed left it as it was.
    bool
    refused_script(
        unsigned _seed,
        bool     _bounded
    )
    {
        DRandom               random = { std::mt19937(_seed) };
        pool                  from   = { -1, 0 };
        struct dj_table_alloc giving = { pool_reallocate, pool_release, &from };
        const struct dj_table_alloc none = d_table_alloc_none();
        int                   buffer[12];  // filled before it is read
        const std::size_t     start  = random.below(3u);
        struct dj_table       c      = (_bounded)
            ? d_table_over2(buffer,
                            0u,
                            start,
                            sizeof(int),
                            (start == 0u) ? 0u : (12u / start))
            : d_table_empty_of(start,
                               sizeof(int));
        const struct dj_table_alloc* const alloc = (_bounded) ? &none : &giving;
        const int             full   = (_bounded) ? D_TABLE_STATUS_CAPACITY
                                                  : D_TABLE_STATUS_NO_MEMORY;
        bool                  ok     = true;

        for (unsigned step = 0;
             ( (ok) &&
               (step < 80u) );
             ++step)
        {
            // a third of the time there is nothing to be had
            from.grants = (random.below(3u) == 0u) ? 0 : -1;

            const struct dj_table was    = c;
            const cells           before = c_cells(c);
            const std::size_t     rows   = c.extent[0];
            const std::size_t     cols   = c.extent[1];
            const std::size_t     wide   = ( (rows == 0u) &&
                                             (cols == 0u) )
                                               ? (1u + random.below(3u))
                                               : cols;
            const cells           across = random.some(wide);
            const cells           down   = random.some(rows);
            int                   status = D_TABLE_STATUS_OK;

            switch (random.below(6u))
            {
                case 0: case 1:
                    status = d_table_push_row(&c,
                                              across.data(),
                                              wide,
                                              alloc);
                    break;
                case 2:
                    status = d_table_insert_row(&c,
                                                random.below(rows + 1u),
                                                across.data(),
                                                wide,
                                                alloc);
                    break;
                case 3:
                    status = d_table_insert_column(&c,
                                                   random.below(cols + 1u),
                                                   down.data(),
                                                   rows,
                                                   alloc);
                    break;
                case 4:
                    status = d_table_resize(&c,
                                            random.below(7u),
                                            random.below(7u),
                                            D_NULLPTR,
                                            alloc);
                    break;
                default:
                    status = (random.below(3u) == 0u)
                        ? d_table_resize(&c,
                                         0u,
                                         0u,
                                         D_NULLPTR,
                                         alloc)
                        : d_table_pop_row(&c);
                    status = D_TABLE_STATUS_OK;
                    break;
            }

            if ( (status != D_TABLE_STATUS_OK) &&
                 ( (status != full)                ||
                   (c.extent[0] != was.extent[0])  ||
                   (c.extent[1] != was.extent[1])  ||
                   (c.capacity != was.capacity)    ||
                   (c.cells != was.cells)          ||
                   (c_cells(c) != before) ) )
            {
                std::printf("  seed %u, step %u: refused with %d, a table of "
                            "%lux%lu became %lux%lu\n",
                            _seed,
                            step,
                            status,
                            static_cast<unsigned long>(rows),
                            static_cast<unsigned long>(cols),
                            static_cast<unsigned long>(c.extent[0]),
                            static_cast<unsigned long>(c.extent[1]));
                ok = false;
            }

            ok = ( (ok) &&
                   (d_table_holds_invariant(&c)) );
        }

        if (!_bounded)
        {
            d_table_release(&c,
                            alloc);
        }

        return ( (ok) &&
                 (from.blocks == 0) );
    }

    //==========================================================================
    // 2.  COVERS
    //==========================================================================

    // shape
    //   struct: a domain of one to three coordinates, and its positions in
    // order.
    struct shape
    {
        std::vector<std::size_t>           extents;
        std::vector<struct dj_table_index> positions;
        struct dj_table_domain             domain;
    };

    // make_shape
    //   function: a shape of the C face with the extents given.
    shape
    make_shape(
        const std::vector<std::size_t>& _extents
    )
    {
        const re_std::uint32_t   rank  =
            static_cast<re_std::uint32_t>(_extents.size());
        std::vector<std::size_t> at(_extents.size(),
                                    0u);
        shape                    out   =
        {
            _extents,
            {},
            d_table_domain_make(_extents.data(),
                                rank)
        };
        std::size_t              total = 1;

        for (std::size_t extent : _extents)
        {
            total *= extent;
        }

        for (std::size_t i = 0; i < total; ++i)
        {
            std::size_t rest = i;

            for (std::size_t r = _extents.size(); r > 0u; --r)
            {
                at[r - 1u] = rest % _extents[r - 1u];
                rest      /= _extents[r - 1u];
            }

            out.positions.push_back(d_table_index_of(at.data(),
                                                     rank));
        }

        return out;
    }

    // random_region
    //   function: a box somewhere in a domain, or partly outside it.
    struct dj_table_region
    random_region(
        const shape& _shape,
        DRandom&     _random
    )
    {
        std::vector<std::size_t> origins;
        std::vector<std::size_t> spans;

        for (std::size_t extent : _shape.extents)
        {
            origins.push_back(_random.below(extent));
            spans.push_back(1u + _random.below(2u) + (_random.below(4u) / 3u));
        }

        return d_table_region_make(
                   origins.data(),
                   spans.data(),
                   static_cast<re_std::uint32_t>(origins.size()));
    }

    // held
    //   function: whether a position is in a box, coordinate by coordinate.
    bool
    held(
        const struct dj_table_region& _region,
        const struct dj_table_index&  _index
    )
    {
        for (re_std::uint32_t r = 0; r < _region.rank; ++r)
        {
            if ( (_index.coord[r] < _region.origin[r]) ||
                 (_index.coord[r] >= _region.origin[r] + _region.span[r]) )
            {
                return false;
            }
        }

        return true;
    }

    // paint
    //   function: how many of a domain's positions are in a box.
    std::size_t
    paint(
        const shape&                  _shape,
        const struct dj_table_region& _region
    )
    {
        std::size_t count = 0;

        for (const auto& position : _shape.positions)
        {
            count += (held(_region,
                           position)) ? 1u : 0u;
        }

        return count;
    }

    // share
    //   function: whether two boxes have a position in common, of a domain or
    // of the room around it a box can reach.
    bool
    share(
        const shape&                  _wide,
        const struct dj_table_region& _a,
        const struct dj_table_region& _b
    )
    {
        for (const auto& position : _wide.positions)
        {
            if ( (held(_a,
                       position)) &&
                 (held(_b,
                       position)) )
            {
                return true;
            }
        }

        return false;
    }

    // same_cover
    //   function: whether a cover gives every position the cell the grid it was
    // painted on does.
    bool
    same_cover(
        const std::vector<struct dj_table_region>& _merges,
        std::size_t                                _count,
        const shape&                               _shape
    )
    {
        const struct dj_table_layout layout =
            d_table_layout_over(_merges.data(),
                                _count);

        for (const auto& position : _shape.positions)
        {
            struct dj_table_index anchor = position;
            std::size_t           extent = 1;

            for (std::size_t i = 0; i < _count; ++i)
            {
                if (held(_merges[i],
                         position))
                {
                    extent = d_table_region_extent(_merges[i]);

                    for (re_std::uint32_t r = 0; r < position.rank; ++r)
                    {
                        anchor.coord[r] = _merges[i].origin[r];
                    }
                }
            }

            const struct dj_table_index said =
                d_table_layout_anchor_of(&layout,
                                         position);
            bool                        own  = true;

            for (re_std::uint32_t r = 0; r < position.rank; ++r)
            {
                own = ( (own) &&
                        (anchor.coord[r] == position.coord[r]) );

                if (said.coord[r] != anchor.coord[r])
                {
                    return false;
                }
            }

            if ( (d_table_region_extent(
                      d_table_layout_owner(&layout,
                                           position)) != extent) ||
                 ((d_table_layout_is_anchor(&layout,
                                            position) != 0) != own) )
            {
                return false;
            }
        }

        return (d_table_layout_validate(&layout,
                                        _shape.domain) ==
                D_TABLE_STATUS_OK);
    }

    // cut
    //   function: a box cut in two at a random place, or into every position.
    std::vector<struct dj_table_region>
    cut(
        const struct dj_table_region& _whole,
        DRandom&                      _random
    )
    {
        std::vector<struct dj_table_region> out;
        std::vector<re_std::uint32_t>          along;

        for (re_std::uint32_t r = 0; r < _whole.rank; ++r)
        {
            if (_whole.span[r] > 1u)
            {
                along.push_back(r);
            }
        }

        const re_std::uint32_t    r     = along[_random.below(along.size())];
        const std::size_t      first = 1u + _random.below(_whole.span[r] - 1u);
        struct dj_table_region low   = _whole;
        struct dj_table_region high  = _whole;

        low.span[r]     = static_cast<D_INTERNAL_TABLE_EXTENT>(first);
        high.origin[r]  =
            static_cast<D_INTERNAL_TABLE_EXTENT>(high.origin[r] + first);
        high.span[r]    =
            static_cast<D_INTERNAL_TABLE_EXTENT>(high.span[r] - first);
        out.push_back(low);
        out.push_back(high);

        return out;
    }

    // cover_script
    //   function: merges and splits made at random on one domain; whether each
    // was taken or refused as the painted grid says.
    bool
    cover_script(
        unsigned _seed
    )
    {
        DRandom                             random = { std::mt19937(_seed) };
        std::vector<std::size_t>            extents;
        std::vector<std::size_t>            around;
        const std::size_t                   room   = 1u + random.below(6u);
        std::vector<struct dj_table_region> merges(room);
        std::size_t                         count  = 0;

        for (std::size_t r = 1u + random.below(3u); r > 0u; --r)
        {
            extents.push_back(1u + random.below(4u));
            around.push_back(extents.back() + 3u);
        }

        const shape inside = make_shape(extents);
        const shape wide   = make_shape(around);

        for (unsigned step = 0; step < 60u; ++step)
        {
            const std::size_t before = count;

            if ( (count == 0u) ||
                 (random.below(3u) != 0u) )
            {
                const struct dj_table_region region = random_region(inside,
                                                                    random);
                const std::size_t            whole  = paint(wide,
                                                            region);
                const bool                   in     =
                    (paint(inside,
                           region) == whole);
                bool                         meets  = false;

                for (std::size_t i = 0; i < count; ++i)
                {
                    const bool shares = share(wide,
                                              merges[i],
                                              region);

                    meets = ( (meets) ||
                              (shares) );

                    if ((d_table_regions_overlap(merges[i],
                                                 region) != 0) !=
                        shares)
                    {
                        return false;
                    }
                }

                const int expected =
                    (whole == 1u)     ? D_TABLE_STATUS_SHAPE
                    : (!in)           ? D_TABLE_STATUS_DOMAIN
                    : (meets)         ? D_TABLE_STATUS_COVER
                    : (count == room) ? D_TABLE_STATUS_CAPACITY
                                      : D_TABLE_STATUS_OK;
                const int status   = d_table_layout_merge(merges.data(),
                                                          &count,
                                                          room,
                                                          region,
                                                          inside.domain);

                if ( (status != expected)                      ||
                     (d_table_region_extent(region) != whole)  ||
                     ((d_table_region_is_merge(region) != 0) !=
                      (whole > 1u))                            ||
                     ((d_table_region_within(region,
                                             inside.domain) != 0) !=
                      in) )
                {
                    std::printf("  seed %u, step %u: a merge gave %d, not "
                                "%d\n",
                                _seed,
                                step,
                                status,
                                expected);

                    return false;
                }

                if (count != before + ((expected == D_TABLE_STATUS_OK) ? 1u
                                                                       : 0u))
                {
                    return false;
                }
            }
            else
            {
                const std::size_t which = random.below(count + 1u);
                std::vector<struct dj_table_region> pieces;

                if (which < count)
                {
                    pieces = cut(merges[which],
                                 random);
                }

                // now and then the pieces leave something out, are the same, or
                // one of them is empty; or there is one alone
                const std::size_t wrong    = random.below(8u);
                std::size_t       kept     = 0;
                std::size_t       covered  = 0;
                int               expected = D_TABLE_STATUS_OK;

                if (which < count)
                {
                    if (wrong == 0u)
                    {
                        pieces.pop_back();
                    }
                    else if (wrong == 1u)
                    {
                        pieces[1] = pieces[0];
                    }
                    else if ( (wrong == 2u) &&
                              (paint(wide,
                                     pieces[1]) > 1u) )
                    {
                        pieces[1] = cut(pieces[1],
                                        random)[0];
                    }
                    else if (wrong == 3u)
                    {
                        pieces.push_back(pieces[0]);
                        pieces[2].span[0] = 0u;
                    }

                    for (const auto& piece : pieces)
                    {
                        kept    += (paint(wide,
                                          piece) > 1u) ? 1u : 0u;
                        covered += paint(wide,
                                         piece);
                    }

                    expected =
                        (pieces.size() < 2u)
                            ? D_TABLE_STATUS_SHAPE
                        : ( (wrong == 1u)  ||
                            (wrong == 3u)  ||
                            (covered != paint(wide,
                                              merges[which])) )
                            ? D_TABLE_STATUS_COVER
                        : (count - 1u + kept > room)
                            ? D_TABLE_STATUS_CAPACITY
                            : D_TABLE_STATUS_OK;
                }
                else
                {
                    pieces.resize(2u);
                    expected = D_TABLE_STATUS_DOMAIN;
                }

                const int status = d_table_layout_split(merges.data(),
                                                        &count,
                                                        room,
                                                        which,
                                                        pieces.data(),
                                                        pieces.size());

                if ( (status != expected) ||
                     (count != ((expected == D_TABLE_STATUS_OK)
                                    ? (before - 1u + kept)
                                    : before)) )
                {
                    std::printf("  seed %u, step %u: a split gave %d, not "
                                "%d\n",
                                _seed,
                                step,
                                status,
                                expected);

                    return false;
                }
            }

            if (!same_cover(merges,
                            count,
                            inside))
            {
                std::printf("  seed %u, step %u: the cover isn't the grid's\n",
                            _seed,
                            step);

                return false;
            }
        }

        // a finer domain, whose every position lies over one of this
        std::vector<std::size_t> factors;

        for (std::size_t r = 0; r < extents.size(); ++r)
        {
            factors.push_back(1u + random.below(3u));
            around[r] = extents[r] * factors[r];
        }

        const shape                finer = make_shape(around);
        std::vector<std::size_t>   over(inside.positions.size(),
                                        0u);
        const struct dj_table_domain refined =
            d_table_domain_refine(inside.domain,
                                  factors.data());

        for (std::size_t r = 0; r < around.size(); ++r)
        {
            if (refined.extent[r] != around[r])
            {
                return false;
            }
        }

        for (const auto& position : finer.positions)
        {
            ++over[d_table_domain_linear(
                       inside.domain,
                       d_table_domain_project(position,
                                              factors.data()))];
        }

        for (std::size_t i = 0; i < inside.positions.size(); ++i)
        {
            struct dj_table_index fibre[27];  // filled before it is read
            const std::size_t     size =
                d_table_index_fibre(inside.positions[i],
                                    factors.data(),
                                    fibre,
                                    27u);

            if (size != over[i])
            {
                return false;
            }

            for (std::size_t n = 0; n < size; ++n)
            {
                if (d_table_domain_linear(
                        inside.domain,
                        d_table_domain_project(fibre[n],
                                               factors.data())) != i)
                {
                    return false;
                }
            }
        }

        return true;
    }

    //==========================================================================
    // 3.  RESTRICTIONS
    //==========================================================================

    // compare_ints
    //   function: comp_tau, for cells that are ints.
    int
    compare_ints(
        const void* _a,
        const void* _b,
        void*       _context
    )
    {
        const int a = *static_cast<const int*>(_a);
        const int b = *static_cast<const int*>(_b);

        static_cast<void>(_context);

        return (a > b) - (a < b);
    }

    // tens_of
    //   function: a cell's key, where the bundle is keyed: its tens. The keys
    // are kept in the context, one for each ten.
    const void*
    tens_of(
        const void* _cell,
        void*       _context
    )
    {
        return static_cast<const int*>(_context) +
               (*static_cast<const int*>(_cell) / 10);
    }

    // DBundle
    //   struct: a bundle, and the restrictions it stands for.
    struct DBundle
    {
        struct dj_table_overlay overlay;
        re_std::uint32_t           present;
        std::size_t             capacity;
        std::size_t             multiplicity;
        int                     low;
        int                     high;
    };

    // worn
    //   function: whether rows of cells wear a bundle, each restriction read as
    // containers.tex has it: no more than so many cells; every cell in the
    // interval; the first column in order; no key of the first column more
    // often than so many times.
    bool
    worn(
        const std::vector<cells>& _rows,
        const DBundle&            _bundle
    )
    {
        std::size_t count = 0;

        for (std::size_t r = 0; r < _rows.size(); ++r)
        {
            const int   divide = (_bundle.present & D_TABLE_RESTRICTION_KEYED)
                                     ? 10
                                     : 1;
            std::size_t times  = 0;

            count += _rows[r].size();

            for (int cell : _rows[r])
            {
                if ( ((_bundle.present & D_TABLE_RESTRICTION_DOMAIN) != 0u) &&
                     ( (cell < _bundle.low) ||
                       (cell > _bundle.high) ) )
                {
                    return false;
                }
            }

            if ( ((_bundle.present & D_TABLE_RESTRICTION_SORTED) != 0u)  &&
                 (r > 0u)                                                &&
                 (_rows[r - 1u][0] > _rows[r][0]) )
            {
                return false;
            }

            for (const cells& other : _rows)
            {
                times += ((other[0] / divide) == (_rows[r][0] / divide)) ? 1u
                                                                         : 0u;
            }

            if ( ((_bundle.present & D_TABLE_RESTRICTION_MULTIPLICITY) != 0u) &&
                 (times > _bundle.multiplicity) )
            {
                return false;
            }
        }

        return ( ((_bundle.present & D_TABLE_RESTRICTION_CAPACITY) == 0u) ||
                 (count <= _bundle.capacity) );
    }
}

/*
tests_table_parity_cover
  Merges and splits cells at random on 400 domains of one to three coordinates.
  Tests the following:
  - each merge and split taken, or refused for what is wrong with it
  - the cell and the anchor of every position, as a painted grid has them
  - a finer domain, and the positions over each one of the coarser
*/
static
bool
tests_table_parity_cover()
{
    for (unsigned seed = 1; seed <= 400u; ++seed)
    {
        D_TEST_REQUIRE(cover_script(seed));
    }

    return true;
}

/*
tests_table_parity_overlay
  Appends rows under 600 random bundles of restrictions, one of them and the
meet of two.
  Tests the following:
  - a row taken exactly when the table with it still wears the bundle, and the
    table as it was when it isn't
  - what d_table_overlay_holds says of a table that may not wear it
  - a meet worn by exactly the tables that wear both
*/
static
bool
tests_table_parity_overlay()
{
    static int TENS[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    for (unsigned seed = 1; seed <= 600u; ++seed)
    {
        DRandom random   = { std::mt19937(seed) };
        DBundle bundles[2];

        // the two are keyed alike, for a meet has one projection
        const re_std::uint32_t keyed = (random.below(2u) == 0u)
                                        ? D_TABLE_RESTRICTION_KEYED
                                        : 0u;

        for (DBundle& bundle : bundles)
        {
            bundle.overlay      = d_table_overlay_none();
            bundle.present      = static_cast<re_std::uint32_t>(
                                      random.below(16u)) | keyed;
            bundle.capacity     = 4u + random.below(20u);
            bundle.multiplicity = 1u + random.below(3u);
            bundle.low          = static_cast<int>(random.below(40u));
            bundle.high         = 59 + static_cast<int>(random.below(40u));

            bundle.overlay.present      = bundle.present;
            bundle.overlay.capacity     =
                static_cast<D_INTERNAL_TABLE_EXTENT>(bundle.capacity);
            bundle.overlay.multiplicity =
                static_cast<D_INTERNAL_TABLE_EXTENT>(bundle.multiplicity);
            bundle.overlay.domain_low   = &bundle.low;
            bundle.overlay.domain_high  = &bundle.high;
            bundle.overlay.compare      = compare_ints;
            bundle.overlay.key_of       = (keyed) ? tens_of : D_NULLPTR;
            bundle.overlay.context      = TENS;
        }

        const struct dj_table_overlay meet =
            d_table_overlay_meet(&bundles[0].overlay,
                                 &bundles[1].overlay);
        pool                          from  = { -1, 0 };
        const struct dj_table_alloc   alloc = { pool_reallocate, pool_release,
                                                &from };
        const std::size_t             width = 1u + random.below(3u);
        struct dj_table               kept  = d_table_empty_of(width,
                                                               sizeof(int));
        struct dj_table               both  = d_table_empty_of(width,
                                                               sizeof(int));
        std::vector<cells>            rows;
        std::vector<cells>            both_rows;
        std::vector<cells>            any;
        struct dj_table               all   = d_table_empty_of(width,
                                                               sizeof(int));

        for (unsigned step = 0; step < 24u; ++step)
        {
            cells row = random.some(width);

            // rising more often than not, or few would be sorted
            row[0] = static_cast<int>((step * 4u) + random.below(9u)) % 100;

            // 1.  one bundle
            rows.push_back(row);

            const bool fits   = worn(rows,
                                     bundles[0]);
            const int  status = d_table_overlay_push_row(&kept,
                                                         &bundles[0].overlay,
                                                         row.data(),
                                                         width,
                                                         &alloc);

            if (!fits)
            {
                rows.pop_back();
            }

            D_TEST_REQUIRE((status == D_TABLE_STATUS_OK) == fits);
            D_TEST_REQUIRE(kept.extent[0] == rows.size());
            D_TEST_REQUIRE(d_table_overlay_holds(&kept,
                                                 &bundles[0].overlay) ==
                           D_TABLE_STATUS_OK);

            // 2.  the meet of the two
            both_rows.push_back(row);

            const bool fits_both = ( (worn(both_rows,
                                           bundles[0])) &&
                                     (worn(both_rows,
                                           bundles[1])) );

            if (!fits_both)
            {
                both_rows.pop_back();
            }

            D_TEST_REQUIRE((d_table_overlay_push_row(&both,
                                                     &meet,
                                                     row.data(),
                                                     width,
                                                     &alloc) ==
                            D_TABLE_STATUS_OK) == fits_both);

            // 3.  a table that takes every row
            any.push_back(row);
            D_TEST_REQUIRE(d_table_push_row(&all,
                                            row.data(),
                                            width,
                                            &alloc) ==
                           D_TABLE_STATUS_OK);
            D_TEST_REQUIRE((d_table_overlay_holds(&all,
                                                  &bundles[0].overlay) ==
                            D_TABLE_STATUS_OK) == worn(any,
                                                       bundles[0]));
            D_TEST_REQUIRE((d_table_overlay_holds(&all,
                                                  &meet) ==
                            D_TABLE_STATUS_OK) ==
                           ( (worn(any,
                                   bundles[0])) &&
                             (worn(any,
                                   bundles[1])) ));
        }

        // a meet is at least as strong as either
        D_TEST_REQUIRE(d_table_overlay_stronger_than(&meet,
                                                     &bundles[0].overlay));
        D_TEST_REQUIRE(d_table_overlay_stronger_than(&meet,
                                                     &bundles[1].overlay));

        d_table_release(&kept,
                        &alloc);
        d_table_release(&both,
                        &alloc);
        d_table_release(&all,
                        &alloc);
        D_TEST_REQUIRE(from.blocks == 0);
    }

    return true;
}

/*
tests_table_parity_script
  Runs a dj_table and a DTable through 400 random scripts.
  Tests the following:
  - the status of every structural call, by the enumerator both use
  - the shape and the cells after each, a table without rows or without columns
    among them
  - the storage given back
*/
static
bool
tests_table_parity_script()
{
    for (unsigned seed = 1; seed <= 400u; ++seed)
    {
        D_TEST_REQUIRE(table_script(seed));
    }

    return true;
}

/*
tests_table_parity_clear
  What each means by clear. C's leaves a table of no rows that remembers its
width, so a row of another width is still refused; C++'s leaves one of no rows
and no columns, which takes the next row's.
*/
static
bool
tests_table_parity_clear()
{
    pool                        from  = { -1, 0 };
    const struct dj_table_alloc alloc = { pool_reallocate,
                                          pool_release,
                                          &from };
    struct dj_table             c     = d_table_empty_of(2u,
                                                         sizeof(int));
    cpp_table                   cpp;
    const int                   row[3] = { 1, 2, 3 };

    D_TEST_REQUIRE(d_table_push_row(&c,
                                    row,
                                    2u,
                                    &alloc) == D_TABLE_STATUS_OK);
    D_TEST_REQUIRE(status_of(cpp.push_row(row,
                                          row + 2)) == D_TABLE_STATUS_OK);

    d_table_clear(&c);
    cpp.clear();

    D_TEST_REQUIRE(c.extent[0] == 0u);
    D_TEST_REQUIRE(c.extent[1] == 2u);
    D_TEST_REQUIRE(cpp.rows() == 0u);
    D_TEST_REQUIRE(cpp.cols() == 0u);
    D_TEST_REQUIRE(d_table_push_row(&c,
                                    row,
                                    3u,
                                    &alloc) ==
                   D_TABLE_STATUS_SHAPE);
    D_TEST_REQUIRE(status_of(cpp.push_row(row,
                                          row + 3)) == D_TABLE_STATUS_OK);

    d_table_release(&c,
                    &alloc);

    return true;
}

/*
tests_table_parity_refused
  Runs the calls that need room on tables that don't get it.
  Tests the following:
  - NO_MEMORY from an allocator that refuses, CAPACITY from a buffer that is
    full
  - a table as it was after either
*/
static
bool
tests_table_parity_refused()
{
    for (unsigned seed = 1; seed <= 300u; ++seed)
    {
        D_TEST_REQUIRE(refused_script(seed,
                                      false));
        D_TEST_REQUIRE(refused_script(seed,
                                      true));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  Runs the suite's cases over the command line's options; its status is the
harness's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_table_parity_script,
                    "random scripts of rows and columns"),
        D_TEST_CASE(tests_table_parity_clear,
                    "a table cleared, whose width only C's keeps"),
        D_TEST_CASE(tests_table_parity_refused,
                    "the same where there is no room"),
        D_TEST_CASE(tests_table_parity_cover,
                    "merged cells and a painted grid"),
        D_TEST_CASE(tests_table_parity_overlay,
                    "restrictions and what each of them means")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "table",
          "a dj_table and a DTable, step by step",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "table",
        "C's table against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "table parity",
                              modules,
                              1);
}
