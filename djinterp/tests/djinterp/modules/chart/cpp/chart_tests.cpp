/*******************************************************************************
* djinterp [chart]                                               chart_tests.cpp
*
* The tests of the charts' C++ suite, one after another.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/chart/cpp/chart_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.hpp"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/modules/chart/cpp/chart.hpp"  // tested
#include "../../../../../inc/djinterp/modules/render/cpp/scene2d.hpp"  // DScene2D
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <chrono>       // std::chrono::system_clock
#include <cstring>      // std::memcmp, std::strcmp
#include <string>       // std::string
#include <type_traits>  // std::is_nothrow_move_constructible
#include <utility>      // std::move
#include <vector>       // std::vector


namespace ch = ::djinterp::chart;
namespace r2 = ::djinterp::render2d;

NS_DJINTERP
NS_TESTING
NS_INTERNAL

    // DChartSale struct: a row as a program has one.
    struct DChartSale
    {
        std::string      region;
        int              year;
        double           units;
        bool             open;
        unsigned char    shops;
        const char*      note;
        long long        cents;
        re_std::uint32_t id;
    };

    /**
     * @brief What four shops sold.
     *
     * @return the rows.
     */
    static
    std::vector<DChartSale>
    chart_sales()
    {
        std::vector<DChartSale> rows;

        rows.push_back({ "North", 2025, 120.0, true, 3u, "a", 1LL << 40, 7u });
        rows.push_back({ "South", 2025, 86.0, false, 2u, NULL, -5LL, 8u });
        rows.push_back({ "North", 2026, 142.0, true, 4u, "b", 0LL, 9u });
        rows.push_back({ "South", 2026, 79.0, true, 255u, "a", 1LL, 10u });

        return rows;
    }

    /**
     * @brief A table of them.
     *
     * @return it.
     */
    static
    ch::DChartFrame
    chart_table()
    {
        const std::vector<DChartSale> rows = chart_sales();
        ch::DChartFrame               table;

        table.add("region",
                  rows,
                  &DChartSale::region)
             .add("year",
                  rows,
                  &DChartSale::year)
             .add("units",
                  rows,
                  &DChartSale::units)
             .labelled("units",
                       "Units, t");

        return table;
    }

NS_END  // internal

/*
tests_chart_types
  - each is the C struct, with no field added
  - a table and a chart are given up without a copy, and a chart has none
*/
bool
tests_chart_types()
{
    D_TEST_EXPECT(sizeof(ch::DChartFrame) == sizeof( ::dj_chart_frame));
    D_TEST_EXPECT(sizeof(ch::DChartStep) == sizeof( ::dj_chart_step));
    D_TEST_EXPECT(sizeof(ch::DChartBy) == sizeof( ::dj_chart_bind_one));
    D_TEST_EXPECT(sizeof(ch::DChart) == sizeof( ::dj_chart));
    D_TEST_EXPECT(std::is_nothrow_move_constructible<ch::DChartFrame>::value);
    D_TEST_EXPECT(std::is_nothrow_move_constructible<ch::DChart>::value);
    D_TEST_EXPECT(!std::is_copy_constructible<ch::DChart>::value);
    D_TEST_EXPECT(ch::chart_from<bool>::value == D_CHART_FROM_BOOL);
    D_TEST_EXPECT(ch::chart_from<signed char>::value == D_CHART_FROM_INT8);
    D_TEST_EXPECT(ch::chart_from<short>::value == D_CHART_FROM_INT16);
    D_TEST_EXPECT(ch::chart_from<unsigned>::value == D_CHART_FROM_UINT32);
    D_TEST_EXPECT(ch::chart_from<unsigned long long>::value ==
                  D_CHART_FROM_UINT64);
    D_TEST_EXPECT(ch::chart_from<const char*>::value == D_CHART_FROM_TEXT);

    return true;
}

/*
tests_chart_columns
  - a column is each member of a struct in a vector, or a vector itself
  - strings, truths and the times of a clock are columns too
*/
bool
tests_chart_columns()
{
    const std::vector<internal::DChartSale> rows = internal::chart_sales();
    ch::DChartFrame                         table;

    table.add("region",
              rows,
              &internal::DChartSale::region)
         .add("year",
              rows,
              &internal::DChartSale::year)
         .add("units",
              rows,
              &internal::DChartSale::units)
         .add("open",
              rows,
              &internal::DChartSale::open)
         .add("shops",
              rows,
              &internal::DChartSale::shops)
         .add("note",
              rows,
              &internal::DChartSale::note)
         .add("cents",
              rows,
              &internal::DChartSale::cents)
         .add("id",
              rows,
              &internal::DChartSale::id);
    D_TEST_REQUIRE(table.whole());
    D_TEST_EXPECT( (table.count == 8u) &&
                   (table.rows == 4u) );

    for (re_std::uint32_t row = 0u; row < 4u; ++row)
    {
        const internal::DChartSale& sale = rows[row];

        D_TEST_EXPECT(sale.region == ::d_chart_column_name(
                                           table.column("region"),
                                           table.column("region")->codes[row]));
        D_TEST_EXPECT(table.column("year")->numbers[row] ==
                      static_cast<double>(sale.year));
        D_TEST_EXPECT(table.column("units")->numbers[row] == sale.units);
        D_TEST_EXPECT(table.column("open")->codes[row] == (sale.open
                                                           ? 1u
                                                           : 0u));
        D_TEST_EXPECT(table.column("shops")->numbers[row] ==
                      static_cast<double>(sale.shops));
        D_TEST_EXPECT(table.column("cents")->numbers[row] ==
                      static_cast<double>(sale.cents));
        D_TEST_EXPECT(table.column("id")->numbers[row] ==
                      static_cast<double>(sale.id));
    }

    D_TEST_EXPECT(table.column("note")->codes[1] == D_CHART_NO_NAME);
    D_TEST_EXPECT(table.column("nothing") == NULL);

    ch::DChartFrame more;
    std::vector<std::chrono::system_clock::time_point> clock(2u);

    clock[1] += std::chrono::hours(36);
    more.add("truths",
             std::vector<bool>{ true, false })
        .add("strings",
             std::vector<std::string>{ "b", "a" })
        .add("floats",
             std::vector<float>{ 0.5f, 2.0f })
        .times("seconds",
               std::vector<double>{ 60.0, 120.0 })
        .times("clock",
               clock)
        .ordered("strings",
                 { "a", "b" });
    D_TEST_REQUIRE(more.whole());
    D_TEST_EXPECT( (more.column("truths")->codes[0] == 1u)   &&
                   (more.column("strings")->codes[0] == 1u)  &&
                   (more.column("floats")->numbers[1] == 2.0) );
    D_TEST_EXPECT( (more.column("seconds")->type == D_CHART_TIME) &&
                   (more.column("clock")->numbers[1] == 129600.0) );
    more.add("empty",
             std::vector<double>());
    D_TEST_EXPECT(!more.whole());

    return true;
}

/*
tests_chart_owned
  - a copy has rows of its own, and what is moved leaves nothing
  - a chart that is moved is told and drawn as before
*/
bool
tests_chart_owned()
{
    ch::DChartFrame table = internal::chart_table();
    ch::DChartFrame copy(table);

    D_TEST_EXPECT( (copy.rows == 4u) &&
                   (copy.count == 3u) );
    D_TEST_EXPECT(copy.column("units")->numbers !=
                  table.column("units")->numbers);
    D_TEST_EXPECT(std::strcmp(copy.column("units")->label,
                              "Units, t") == 0);

    ch::DChartFrame taken(std::move(copy));

    D_TEST_EXPECT( (taken.rows == 4u) &&
                   (copy.count == 0u) );
    copy = taken;
    D_TEST_EXPECT( (copy.rows == 4u) &&
                   (taken.rows == 4u) );
    copy = ch::DChartFrame();
    D_TEST_EXPECT(copy.count == 0u);

    ch::DChart   chart;
    r2::DScene2D scene;

    chart.titled("Sales")
         .add(table,
              ::d_chart_dots())
         .x("year")
         .y("units");

    ch::DChart other(std::move(chart));

    D_TEST_EXPECT( (chart.count == 0u) &&
                   (other.count == 1u) );
    D_TEST_EXPECT(other.picture(scene));
    chart = std::move(other);
    D_TEST_EXPECT( (chart.count == 1u) &&
                   (chart.picture(scene)) );
    D_TEST_EXPECT( (chart.pick(2u).found)      &&
                   (chart.pick(2u).row == 1u)  &&
                   (!chart.pick(99u).found) );

    return true;
}

/*
tests_chart_steps
  - a step is told what it goes by one column after another, or some at once
  - what the steps make is a table
*/
bool
tests_chart_steps()
{
    const ch::DChartFrame table = internal::chart_table();
    const ch::DChartStep  sum(::d_chart_summary("units",
                                                D_CHART_SUM));
    const ch::DChartFrame sums  = ch::chart_steps({ sum.with("region") },
                                                  table);

    D_TEST_REQUIRE(sums.whole());
    D_TEST_EXPECT( (sums.rows == 2u) &&
                   (sums.column("units_sum")->numbers[0] == 262.0) );

    const ch::DChartFrame both = ch::chart_steps(
        { sum.with({ "region", "year" }).named("all").keeping(),
          ch::DChartStep(::d_chart_sorted("units", false)) },
        table);

    D_TEST_REQUIRE(both.whole());
    D_TEST_EXPECT( (both.rows == 4u) &&
                   (both.column("all_sum")->numbers[0] == 79.0) );
    D_TEST_EXPECT(!ch::chart_steps({ sum.with("shop") }, table).whole());

    return true;
}

/*
tests_chart_drawn
  - a chart told in C++ draws what the same calls to the C face do
*/
bool
tests_chart_drawn()
{
    const ch::DChartFrame table = internal::chart_table();
    ch::DChart            told;
    ::dj_chart            chart;  // begun before it is read
    r2::DScene2D          scenes[2];

    told.titled("Sales",
                "by region")
        .sized(500.0,
               300.0)
        .in(::d_chart_flat())
        .looking(told.options.look)
        .panelled(NULL,
                  NULL)
        .labelled(D_CHART_Y,
                  "Tons");
    told.add(table,
             ::d_chart_boxes())
        .step(::d_chart_ranked("region",
                               "units",
                               true))
        .x("region")
        .y(std::string("units"))
        .color("year")
        .beside("year");
    told.add(table,
             ::d_chart_rules())
        .y(100)
        .color(ch::DChartBy::name("Target"))
        .width(2.5)
        .opacity(1);
    told.add(table,
             ::d_chart_words())
        .x("region")
        .y("units")
        .text("units")
        .beside("year")
        .color(::d_color_rgba_u8_from_rgb_hex(0x333333u));
    told.scale(D_CHART_COLOR).measure = ::d_chart_named();
    D_TEST_REQUIRE(told.picture(scenes[0]));

    ::d_chart_init(&chart);
    ::d_chart_title(&chart,
                    "Sales",
                    "by region");
    chart.options.width  = 500.0;
    chart.options.height = 300.0;
    ::d_chart_label(&chart,
                    D_CHART_Y,
                    "Tons");

    ::dj_chart_layer* layer = ::d_chart_add(&chart,
                                            &table,
                                            ::d_chart_boxes());

    ::d_chart_step(layer,
                   ::d_chart_ranked("region",
                                    "units",
                                    true));
    ::d_chart_bind(layer,
                   D_CHART_X,
                   "region");
    ::d_chart_bind(layer,
                   D_CHART_Y,
                   "units");
    ::d_chart_bind(layer,
                   D_CHART_COLOR,
                   "year");
    ::d_chart_bind(layer,
                   D_CHART_BESIDE,
                   "year");
    layer = ::d_chart_add(&chart,
                          &table,
                          ::d_chart_rules());
    ::d_chart_bind_number(layer,
                          D_CHART_Y,
                          100.0);
    ::d_chart_bind_text(layer,
                        D_CHART_COLOR,
                        "Target");
    ::d_chart_bind_number(layer,
                          D_CHART_WIDTH,
                          2.5);
    ::d_chart_bind_number(layer,
                          D_CHART_OPACITY,
                          1.0);
    layer = ::d_chart_add(&chart,
                          &table,
                          ::d_chart_words());
    ::d_chart_bind(layer,
                   D_CHART_X,
                   "region");
    ::d_chart_bind(layer,
                   D_CHART_Y,
                   "units");
    ::d_chart_bind(layer,
                   D_CHART_TEXT,
                   "units");
    ::d_chart_bind(layer,
                   D_CHART_BESIDE,
                   "year");
    ::d_chart_bind_color(layer,
                         ::d_color_rgba_u8_from_rgb_hex(0x333333u));
    ::d_chart_scale(&chart,
                    D_CHART_COLOR)->measure = ::d_chart_named();

    const bool drawn = ::d_chart_picture(
                             &chart,
                             &static_cast< ::dj_scene2d&>(scenes[1]));

    D_TEST_EXPECT(drawn);

    const ::dj_scene2d& a = scenes[0];
    const ::dj_scene2d& b = scenes[1];

    D_TEST_EXPECT( (a.item_count == b.item_count) &&
                   (a.item_count > 20u) );
    D_TEST_EXPECT( (a.text_count == b.text_count) &&
                   (std::memcmp(a.text,
                                b.text,
                                a.text_count) == 0) );

    for (re_std::uint32_t at = 0u; ( (a.item_count == b.item_count) &&
                                     (at < a.item_count) ); ++at)
    {
        D_TEST_EXPECT( (a.items[at].x == b.items[at].x)            &&
                       (a.items[at].y == b.items[at].y)            &&
                       (a.items[at].width == b.items[at].width)    &&
                       (a.items[at].height == b.items[at].height)  &&
                       (a.items[at].ref == b.items[at].ref) );
    }

    ::d_chart_release(&chart);

    return true;
}

/*
tests_chart_faults
  - a table says what could not be done to it, and a chart that is drawn of it
    the same
  - a chart says what it was told that can not be
*/
bool
tests_chart_faults()
{
    ch::DChartFrame table = internal::chart_table();
    ch::DChart      chart;
    r2::DScene2D    scene;

    chart.add(table,
              ::d_chart_dots()).x("yeer");
    D_TEST_EXPECT(!chart.picture(scene));
    D_TEST_EXPECT( (chart.fault.code == D_CHART_FAULT_COLUMN)  &&
                   (chart.fault.layer == 0u)                   &&
                   (std::string(chart.fault.text).find("'year'") !=
                    std::string::npos) );
    table.labelled("unit",
                   "Units");
    D_TEST_EXPECT(!table.whole());
    chart = ch::DChart();
    chart.add(table,
              ::d_chart_dots()).x("year");
    D_TEST_EXPECT( (!chart.picture(scene)) &&
                   (std::strcmp(chart.fault.text,
                                table.fault.text) == 0) );
    ::d_chart_fault_init(&table.fault);
    D_TEST_EXPECT(chart.picture(scene));

    return true;
}

NS_END  // testing
NS_END  // djinterp
