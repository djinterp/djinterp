/*******************************************************************************
* djinterp [desc]                                            t_desc_registry.cpp
*
*   The harness of the name registry's C++ face (cpp/desc/of/
* desc_registry.hpp), at every level from C++98 and at each setting of
* D_CFG_DESC_REGISTRY: a C++ type registered by its type, in the program's
* registry and in one of the harness's own; found by its name, and described
* by it as describe describes it; and a registration that ends with its
* object, but not one that another made. A standalone program, as the other
* tests not yet in DTest are: it prints a line per group and one per failed
* check, ends with "N checks, M failed", and exits 0 only when nothing
* failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/cpp/desc/t_desc_registry.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <cstddef>  // NULL
#include <cstdio>   // std::printf
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/desc/of/desc_registry.hpp"  // the face
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint32_t


unsigned long g_checks   = 0;
unsigned long g_failures = 0;

/**
 * @brief Counts one check, and prints it when it failed.
 *
 * @param[in] _passed      the check's outcome.
 * @param[in] _line        its line.
 * @param[in] _expression  the expression checked, as written.
 */
static
void
d_tests_check(
    bool        _passed,
    int         _line,
    const char* _expression
)
{
    ++g_checks;

    // a check that fails: counted
    if (!_passed)
    {
        ++g_failures;
        std::printf("    FAILED line %d: %s\n",
                    _line,
                    _expression);
    }

    return;
}

// D_TESTS_CHECK
//   macro: a check of _expression, with its line and text.
// A macro, so that a check that fails names the line it stands on.
#define D_TESTS_CHECK(_expression)                                             \
    d_tests_check((_expression) ? true : false,                                \
                  __LINE__,                                                    \
                  #_expression)


//==============================================================================
// 1.  THE HARNESS'S TYPES
//==============================================================================

// a_route
//   struct: a C++ type of the harness's: a route by its stops.
template<typename Stop>
struct a_route
{
    uint32_t stops;
};

/**
 * @brief The route's one field: its stops.
 *
 * @param[in] _object  the route.
 * @param[in] _field   the field's index; there is one.
 * @return its value.
 */
template<typename Stop>
struct dj_ostream_value
d_internal_tests_route_read(
    const void* _object,
    uint32_t    _field
)
{
    (void)_field;

    return d_ostream_value_ulong(
        static_cast<const a_route<Stop>*>(_object)->stops);
}

NS_DJINTERP
D_NAMESPACE(desc)

// units<a_route<Stop>>
//   trait: a route's units and field.
template<typename Stop>
struct units<a_route<Stop> >
{
    /**
     * @brief The route's description.
     *
     * @return the description, static.
     */
    static
    const struct dj_desc_type& type()
    {
#if D_CFG_DESC_UNITS
        static const struct dj_desc_op noun[] =
        {
            D_DESC_T("route"), D_DESC_END
        };
        static const struct dj_desc_op with[] =
        {
            D_DESC_F(0u), D_DESC_T(" stop"), D_DESC_PL, D_DESC_END
        };
        static const struct dj_desc_unit rows[] =
        {
            D_DESC_UNIT(D_DESC_RING_NAME,
                        D_DESC_LAYER_TYPE,
                        D_DESC_SLOT_NOUN,
                        0u,
                        0u,
                        noun),
            D_DESC_UNIT(D_DESC_RING_LINE,
                        D_DESC_LAYER_STATE,
                        D_DESC_SLOT_WITH,
                        0u,
                        0u,
                        with)
        };
#endif  // D_CFG_DESC_UNITS
        static const struct dj_desc_type description =
        {
            "a_route",
            "route",
            D_DESC_UNITS_TABLE(rows),
            NULL,
            0u,
            NULL,
            d_internal_tests_route_read<Stop>,
            NULL
        };

        return description;
    }
};

NS_END  // desc
NS_END  // djinterp

// the harness's two routes: one template, two types
typedef a_route<int>  route_type;
typedef a_route<char> other_route_type;

namespace desc = djinterp::desc;


//==============================================================================
// 2.  CHECKS
//==============================================================================

/**
 * @brief A type registered in a registry of the harness's own, at every
 *        setting.
 */
static
void
d_tests_own()
{
    struct dj_desc_registry own = { NULL, NULL, 0u, 0u, NULL };
    struct dj_desc_named    room[2];
    const route_type        route = { 3u };

    std::printf("  a registry of its own\n");
    D_TESTS_CHECK(d_desc_registry_init(&own, room, 2u) ==
                  D_DESC_REGISTRY_DONE);
    D_TESTS_CHECK(desc::register_type<route_type>(own, "city::route") ==
                  D_DESC_REGISTRY_DONE);
    D_TESTS_CHECK(desc::register_type<route_type>(own, "city::route") ==
                  D_DESC_REGISTRY_HELD);
    D_TESTS_CHECK(desc::register_type<other_route_type>(own, "city::route") ==
                  D_DESC_REGISTRY_TAKEN);

    // found by the name, by the type's own, and by the start of neither
    D_TESTS_CHECK(desc::find_type("city::route", own) ==
                  &desc::units<route_type>::type());
    D_TESTS_CHECK(desc::find_type(std::string("a_route"), own) ==
                  &desc::units<route_type>::type());
    D_TESTS_CHECK(desc::find_type("city", own) == NULL);
    D_TESTS_CHECK(desc::find_type(std::string("a_route\0x", 9u), own) == NULL);

    // described as describe does, and not at all without a type or an object
    D_TESTS_CHECK(desc::describe_named("city::route",
                                       &route,
                                       D_DESC_RING_LINE,
                                       D_DESC_LAYERS_OPTION,
                                       0u,
                                       own) ==
                  desc::describe(route,
                                 D_DESC_RING_LINE));
    D_TESTS_CHECK(desc::describe_named("city::rout",
                                       &route,
                                       D_DESC_RING_LINE,
                                       D_DESC_LAYERS_OPTION,
                                       0u,
                                       own).empty());
    D_TESTS_CHECK(desc::describe_named("city::route",
                                       NULL,
                                       D_DESC_RING_LINE,
                                       D_DESC_LAYERS_OPTION,
                                       0u,
                                       own).empty());

    // for as long as an object lives
    {
        const desc::DRegistration<other_route_type> held(own, "sea::route");
        const desc::DRegistration<other_route_type> again(own, "sea::route");
        const desc::DRegistration<other_route_type> full(own, "air::route");

        D_TESTS_CHECK(held.status() == D_DESC_REGISTRY_DONE);
        D_TESTS_CHECK(again.status() == D_DESC_REGISTRY_HELD);
        D_TESTS_CHECK(full.status() == D_DESC_REGISTRY_FULL);
        D_TESTS_CHECK(desc::find_type("sea::route", own) ==
                      &desc::units<other_route_type>::type());

        // one that found it held leaves it
        {
            const desc::DRegistration<other_route_type> third(own,
                                                              "sea::route");

            D_TESTS_CHECK(third.status() == D_DESC_REGISTRY_HELD);
        }

        D_TESTS_CHECK(desc::find_type("sea::route", own) != NULL);
    }

    D_TESTS_CHECK(desc::find_type("sea::route", own) == NULL);
    D_TESTS_CHECK(desc::find_type("city::route", own) != NULL);

    return;
}

/**
 * @brief A type in the program's registry, as the build has it.
 */
static
void
d_tests_program()
{
    const route_type route = { 1u };

    std::printf("  the program's registry\n");
    {
        const desc::DRegistration<route_type> held("city::route");

        D_TESTS_CHECK(held.status() == D_DESC_REGISTRY_DONE);
#if D_INTERNAL_DESC_REGISTRY
        D_TESTS_CHECK(desc::find_type("city::route") ==
                      &desc::units<route_type>::type());
        D_TESTS_CHECK(desc::describe_named("city::route",
                                           &route,
                                           D_DESC_RING_LINE) ==
                      desc::describe(route,
                                     D_DESC_RING_LINE));
#else
        D_TESTS_CHECK(desc::find_type("city::route") == NULL);
        D_TESTS_CHECK(desc::describe_named("city::route",
                                           &route).empty());
#endif  // D_INTERNAL_DESC_REGISTRY
    }

    D_TESTS_CHECK(desc::find_type("city::route") == NULL);

    // by the description's own name, and taken out by it
    {
        const desc::DRegistration<route_type> held;

        D_TESTS_CHECK(held.status() == D_DESC_REGISTRY_DONE);
        D_TESTS_CHECK((desc::find_type("a_route") != NULL) ==
                      (D_INTERNAL_DESC_REGISTRY != 0));
    }

    D_TESTS_CHECK(desc::find_type("a_route") == NULL);
    D_TESTS_CHECK(desc::register_type<route_type>("city::route") ==
                  D_DESC_REGISTRY_DONE);
    D_TESTS_CHECK((desc::find_type("dj_arena") != NULL) ==
                  (D_INTERNAL_DESC_REGISTRY == 2));

    return;
}

/**
 * @brief Runs the harness.
 *
 * @return 0 when nothing failed.
 */
int
main()
{
    std::printf("cpp/desc/of/desc_registry.hpp\n");
    d_tests_own();
    d_tests_program();
    std::printf("%lu checks, %lu failed\n",
                g_checks,
                g_failures);

    return (g_failures == 0u) ? 0 : 1;
}
