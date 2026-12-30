/*******************************************************************************
* djinterp [desc]                                               container_desc.c
*
*   The containers' describers: a registry, an enum map and a pointer vector,
* each a field list, a unit table, a plan and a reader over the container's
* fields, and for the first two their names or keys as contents.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/container_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/container_desc.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

#if D_INTERNAL_DESC_OF_CONTAINER


//==============================================================================
// 1.  COMMON
//==============================================================================
//   Every container here counts what it holds and what it has room for, as
// fields 0 and 1 of its field list, and says both alike.

// D_CONTAINER_DESC_COUNT
//   constant: a container's count, field 0 of each field list.
#define D_CONTAINER_DESC_COUNT  0u

// D_CONTAINER_DESC_CAPACITY
//   constant: what a container has room for, field 1 of each field list.
#define D_CONTAINER_DESC_CAPACITY  1u

// D_CONTAINER_DESC_IF_EMPTY
//   constant: a container's plan bit for nothing in it, at the line.
#define D_CONTAINER_DESC_IF_EMPTY  (1u << 0)

// D_CONTAINER_DESC_IF_COUNTED
//   constant: a container's plan bit for its count, at the line.
#define D_CONTAINER_DESC_IF_COUNTED  (1u << 1)

// D_CONTAINER_DESC_IF_ROOM
//   constant: a container's plan bit for room past its count, in the
// sentence.
#define D_CONTAINER_DESC_IF_ROOM  (1u << 2)

// D_CONTAINER_DESC_SEEN
//   macro: a field list's row of a container's state now.
// A macro, so that it can stand in a static table's initialiser.
#define D_CONTAINER_DESC_SEEN(key_, label_, layer_, importance_)               \
    D_DESC_FIELD((key_),                                                       \
                 (label_),                                                     \
                 (layer_),                                                     \
                 (importance_),                                                \
                 D_DESC_TRUTH_OBSERVED)

/**
 * @brief What every container's plan says: that it is empty, or its count, at
 *        the line; and in the sentence its room, where it has some to spare.
 *
 * @param[in] _count     its count.
 * @param[in] _capacity  its room.
 * @param[in] _ring      the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_container_desc_sizes(
    size_t   _count,
    size_t   _capacity,
    uint32_t _ring
)
{
    uint32_t bits = 0u;

    // at the line
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (_count == 0u) ? D_CONTAINER_DESC_IF_EMPTY
                               : D_CONTAINER_DESC_IF_COUNTED;
    }

    // in the sentence
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (_capacity > _count) ? D_CONTAINER_DESC_IF_ROOM : 0u;
    }

    return bits;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
// what the containers' units share: "empty", and their room
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_container_desc_ops_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, COST)
static const struct dj_desc_op dj_internal_container_desc_ops_room[] =
    { D_DESC_T("room for "), D_DESC_F(D_CONTAINER_DESC_CAPACITY),
      D_DESC_END };
#endif

// D_CONTAINER_DESC_EMPTY_UNIT
//   macro: the unit for nothing in a container, and nothing in a build that
// says no such state.
// A macro, so that each container's unit table can hold it.
#if D_DESC_BUILT(LINE, STATE)
    #define D_CONTAINER_DESC_EMPTY_UNIT                                        \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_STATE,                                        \
                    D_DESC_SLOT_CONDITION,                                     \
                    D_CONTAINER_DESC_IF_EMPTY,                                 \
                    0u,                                                        \
                    dj_internal_container_desc_ops_empty),
#else
    #define D_CONTAINER_DESC_EMPTY_UNIT
#endif

// D_CONTAINER_DESC_NOUN_UNIT
//   macro: a container's noun.
// A macro, so that each container's unit table can hold it.
#define D_CONTAINER_DESC_NOUN_UNIT(ops_)                                       \
    D_DESC_UNIT(D_DESC_RING_NAME,                                              \
                D_DESC_LAYER_TYPE,                                             \
                D_DESC_SLOT_NOUN,                                              \
                0u,                                                            \
                0u,                                                            \
                ops_),

// D_CONTAINER_DESC_COUNT_UNIT
//   macro: the unit for a container's count, its words the container's own,
// and nothing in a build that says no contents.
// A macro, so that each container's unit table can hold it.
#if D_DESC_BUILT(LINE, CONTENTS)
    #define D_CONTAINER_DESC_COUNT_UNIT(ops_)                                  \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_CONTENTS,                                     \
                    D_DESC_SLOT_WITH,                                          \
                    D_CONTAINER_DESC_IF_COUNTED,                               \
                    0u,                                                        \
                    ops_),
#else
    #define D_CONTAINER_DESC_COUNT_UNIT(ops_)
#endif

// D_CONTAINER_DESC_ROOM_UNIT
//   macro: the unit for a container's room, and nothing in a build that says
// no cost.
// A macro, so that each container's unit table can hold it.
#if D_DESC_BUILT(SENTENCE, COST)
    #define D_CONTAINER_DESC_ROOM_UNIT                                         \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_COST,                                         \
                    D_DESC_SLOT_WITH,                                          \
                    D_CONTAINER_DESC_IF_ROOM,                                  \
                    0u,                                                        \
                    dj_internal_container_desc_ops_room),
#else
    #define D_CONTAINER_DESC_ROOM_UNIT
#endif
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS


//==============================================================================
// 2.  A REGISTRY
//==============================================================================

// D_CONTAINER_DESC_REG_ROW_SIZE
//   constant: a row's bytes, field 2 of a registry's field list.
#define D_CONTAINER_DESC_REG_ROW_SIZE  2u

// D_CONTAINER_DESC_REG_NAMES
//   constant: a registry's names, its keys and their aliases, field 3.
#define D_CONTAINER_DESC_REG_NAMES  3u

// D_CONTAINER_DESC_REG_NAME_ROOM
//   constant: how many names there is room for, field 4.
#define D_CONTAINER_DESC_REG_NAME_ROOM  4u

// D_CONTAINER_DESC_REG_FROZEN
//   constant: whether a registry takes no change, field 5.
#define D_CONTAINER_DESC_REG_FROZEN  5u

// D_CONTAINER_DESC_REG_SORTED
//   constant: whether a registry keeps its rows in key order, field 6.
#define D_CONTAINER_DESC_REG_SORTED  6u

// D_CONTAINER_DESC_REG_ANY_CASE
//   constant: whether a registry's names ignore case, field 7.
#define D_CONTAINER_DESC_REG_ANY_CASE  7u

// D_CONTAINER_DESC_REG_STATIC
//   constant: whether a registry's arrays are the program's static ones,
// field 8.
#define D_CONTAINER_DESC_REG_STATIC  8u

// D_CONTAINER_DESC_REG_FREES
//   constant: whether a registry frees what each row holds, field 9.
#define D_CONTAINER_DESC_REG_FREES  9u

// D_CONTAINER_DESC_REG_BATCH
//   constant: what a registry does with a batch that fails, field 10.
#define D_CONTAINER_DESC_REG_BATCH  10u

// D_CONTAINER_DESC_REG_IF_FROZEN
//   constant: a registry's plan bit for being frozen, at the line.
#define D_CONTAINER_DESC_REG_IF_FROZEN  (1u << 3)

// D_CONTAINER_DESC_REG_IF_NAMES
//   constant: a registry's plan bit for its names, in the sentence.
#define D_CONTAINER_DESC_REG_IF_NAMES  (1u << 4)

// D_CONTAINER_DESC_REG_IF_NAMELESS
//   constant: a registry's plan bit for rows and no names, in the sentence:
// a static registry whose lookup nothing has built yet.
#define D_CONTAINER_DESC_REG_IF_NAMELESS  (1u << 5)

// D_CONTAINER_DESC_REG_IF_ANY_CASE
//   constant: a registry's plan bit for names that ignore case, in detail.
#define D_CONTAINER_DESC_REG_IF_ANY_CASE  (1u << 6)

// D_CONTAINER_DESC_REG_IF_SORTED
//   constant: a registry's plan bit for rows kept in key order, in detail.
#define D_CONTAINER_DESC_REG_IF_SORTED  (1u << 7)

// D_CONTAINER_DESC_REG_IF_ROW_SIZE
//   constant: a registry's plan bit for a row's bytes, in detail.
#define D_CONTAINER_DESC_REG_IF_ROW_SIZE  (1u << 8)

// D_CONTAINER_DESC_REG_IF_STATIC
//   constant: a registry's plan bit for static rows, in detail.
#define D_CONTAINER_DESC_REG_IF_STATIC  (1u << 9)

// D_CONTAINER_DESC_REG_IF_FREES
//   constant: a registry's plan bit for freeing what its rows hold, in
// detail.
#define D_CONTAINER_DESC_REG_IF_FREES  (1u << 10)

/**
 * @brief Whether a registry has a flag.
 *
 * @param[in] _registry  the registry.
 * @param[in] _flag      an enum dj_registry_flag.
 * @return 1 when it has; else 0.
 */
static
int
d_internal_container_desc_reg_has(
    const struct dj_registry* _registry,
    enum dj_registry_flag     _flag
)
{
    return ((_registry->flags & (unsigned int)_flag) != 0u) ? 1 : 0;
}

/**
 * @brief Whether a registry frees what each row holds: it is told that its
 *        rows are its own, and has a function to do it with.
 *
 * @param[in] _registry  the registry.
 * @return 1 when it does; else 0.
 */
static
int
d_internal_container_desc_reg_frees(
    const struct dj_registry* _registry
)
{
    return ( (d_internal_container_desc_reg_has(
                  _registry,
                  D_REGISTRY_FLAG_OWNS_ROWS) != 0) &&
             (_registry->row_free != NULL) ) ? 1 : 0;
}

/**
 * @brief A registry's plan: frozen, and its count, at the line; its names, or
 *        that it has none, and its room in the sentence; and in detail a
 *        row's bytes, and how it keeps its rows and names.
 *
 * @param[in] _object  the registry described, a struct dj_registry.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_container_desc_reg_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_registry* const registry =
        (const struct dj_registry*)_object;
    uint32_t bits = d_internal_container_desc_sizes(registry->count,
                                                    registry->capacity,
                                                    _ring);

    // at the line: whether it can change
    if ( (_ring >= D_DESC_RING_LINE) &&
         (d_internal_container_desc_reg_has(registry,
                                            D_REGISTRY_FLAG_FROZEN) != 0) )
    {
        bits |= D_CONTAINER_DESC_REG_IF_FROZEN;
    }

    // in the sentence: its names, or rows that nothing finds
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (registry->lookup_count != 0u)
                    ? D_CONTAINER_DESC_REG_IF_NAMES
                    : (registry->count != 0u)
                          ? D_CONTAINER_DESC_REG_IF_NAMELESS : 0u;
    }

    // in detail: how it keeps its rows and names
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (registry->row_size != 0u)
                    ? D_CONTAINER_DESC_REG_IF_ROW_SIZE : 0u;
        bits |= (d_internal_container_desc_reg_has(
                     registry,
                     D_REGISTRY_FLAG_CASE_INSENSITIVE) != 0)
                    ? D_CONTAINER_DESC_REG_IF_ANY_CASE : 0u;
        bits |= (d_internal_container_desc_reg_has(
                     registry,
                     D_REGISTRY_FLAG_SORTED) != 0)
                    ? D_CONTAINER_DESC_REG_IF_SORTED : 0u;
        bits |= (d_internal_container_desc_reg_has(
                     registry,
                     D_REGISTRY_FLAG_STATIC_ROWS) != 0)
                    ? D_CONTAINER_DESC_REG_IF_STATIC : 0u;
        bits |= (d_internal_container_desc_reg_frees(registry) != 0)
                    ? D_CONTAINER_DESC_REG_IF_FREES : 0u;
    }

    return bits;
}

/**
 * @brief What a registry does with a batch that fails, by its flags, the
 *        first of the two first, as its batch calls read them.
 *
 * @param[in] _registry  the registry.
 * @return "atomic", "partial", or "default" where neither flag is set.
 */
static
const char*
d_internal_container_desc_reg_batch(
    const struct dj_registry* _registry
)
{
    // atomic before partial
    if (d_internal_container_desc_reg_has(
            _registry,
            D_REGISTRY_FLAG_BATCH_ATOMIC) != 0)
    {
        return "atomic";
    }

    return (d_internal_container_desc_reg_has(
                _registry,
                D_REGISTRY_FLAG_BATCH_PARTIAL) != 0) ? "partial" : "default";
}

/**
 * @brief Reads one of a registry's fields.
 *
 * @param[in] _object  the registry described, a struct dj_registry.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_container_desc_reg_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_registry* const registry =
        (const struct dj_registry*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_CONTAINER_DESC_COUNT:
            return d_ostream_value_size(registry->count);
        case D_CONTAINER_DESC_CAPACITY:
            return d_ostream_value_size(registry->capacity);
        case D_CONTAINER_DESC_REG_ROW_SIZE:
            return d_ostream_value_size(registry->row_size);
        case D_CONTAINER_DESC_REG_NAMES:
            return d_ostream_value_size(registry->lookup_count);
        case D_CONTAINER_DESC_REG_NAME_ROOM:
            return d_ostream_value_size(registry->lookup_capacity);
        case D_CONTAINER_DESC_REG_FROZEN:
            return d_ostream_value_bool(
                d_internal_container_desc_reg_has(registry,
                                                  D_REGISTRY_FLAG_FROZEN));
        case D_CONTAINER_DESC_REG_SORTED:
            return d_ostream_value_bool(
                d_internal_container_desc_reg_has(registry,
                                                  D_REGISTRY_FLAG_SORTED));
        case D_CONTAINER_DESC_REG_ANY_CASE:
            return d_ostream_value_bool(
                d_internal_container_desc_reg_has(
                    registry,
                    D_REGISTRY_FLAG_CASE_INSENSITIVE));
        case D_CONTAINER_DESC_REG_STATIC:
            return d_ostream_value_bool(
                d_internal_container_desc_reg_has(
                    registry,
                    D_REGISTRY_FLAG_STATIC_ROWS));
        case D_CONTAINER_DESC_REG_FREES:
            return d_ostream_value_bool(
                d_internal_container_desc_reg_frees(registry));
        case D_CONTAINER_DESC_REG_BATCH:
            return d_ostream_value_text(
                d_internal_container_desc_reg_batch(registry));
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief A registry's contents: its names in the order it searches them, a
 *        list, each with the index of its row; a key's aliases have its row.
 *
 * @param[in]     _object  the registry described, a struct dj_registry.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_container_desc_reg_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_registry* const registry =
        (const struct dj_registry*)_object;
    int                             stopped  = 0;

    // no level for the names
    if (d_desc_enter_list(_sink,
                          "names",
                          "names") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each name, until the sink stops
    for (size_t index = 0u;
         ( (registry->lookup != NULL)        &&
           (index < registry->lookup_count)  &&
           (stopped == 0) );
         ++index)
    {
        const struct dj_registry_lookup_entry* const entry =
            &registry->lookup[index];

        // no level for the name: the sink's limit, or it has stopped
        if (d_desc_enter(_sink,
                         (entry->key != NULL) ? entry->key : "name",
                         NULL) == 0)
        {
            stopped = (_sink->stopped != 0u) ? 1 : 0;

            break;
        }

        stopped = d_desc_emit(_sink,
                              "name",
                              NULL,
                              d_ostream_value_text(entry->key),
                              D_DESC_LAYER_CONTENTS,
                              0u,
                              D_DESC_TRUTH_OBSERVED);
        stopped = (stopped != 0)
                      ? 1
                      : d_desc_emit(_sink,
                                    "row",
                                    "row's index",
                                    d_ostream_value_size(entry->row_index),
                                    D_DESC_LAYER_CONTENTS,
                                    1u,
                                    D_DESC_TRUTH_OBSERVED);
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return ( (stopped != 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_container_desc_ops_registry[] =
    { D_DESC_T("registry"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_container_desc_ops_frozen[] =
    { D_DESC_T("frozen"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, CONTENTS)
static const struct dj_desc_op dj_internal_container_desc_ops_rows[] =
    { D_DESC_F(D_CONTAINER_DESC_COUNT), D_DESC_T(" row"), D_DESC_PL,
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, CONTENTS)
static const struct dj_desc_op dj_internal_container_desc_ops_names[] =
    { D_DESC_F(D_CONTAINER_DESC_REG_NAMES), D_DESC_T(" name"), D_DESC_PL,
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, HEALTH)
static const struct dj_desc_op dj_internal_container_desc_ops_nameless[] =
    { D_DESC_T("None of its rows has a name."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
static const struct dj_desc_op dj_internal_container_desc_ops_any_case[] =
    { D_DESC_T("Its names ignore case."), D_DESC_END };
static const struct dj_desc_op dj_internal_container_desc_ops_sorted[] =
    { D_DESC_T("Its rows are kept in key order."), D_DESC_END };
static const struct dj_desc_op dj_internal_container_desc_ops_static[] =
    { D_DESC_T("Its rows are static."), D_DESC_END };
static const struct dj_desc_op dj_internal_container_desc_ops_frees[] =
    { D_DESC_T("It frees what a row holds."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_container_desc_ops_row_size[] =
    { D_DESC_T("A row takes "), D_DESC_F(D_CONTAINER_DESC_REG_ROW_SIZE),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_container_desc_registry_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_CONTAINER_DESC_REG_IF_FROZEN,
                0u,
                dj_internal_container_desc_ops_frozen),
#endif
    D_CONTAINER_DESC_EMPTY_UNIT
    D_CONTAINER_DESC_NOUN_UNIT(dj_internal_container_desc_ops_registry)
    D_CONTAINER_DESC_COUNT_UNIT(dj_internal_container_desc_ops_rows)
#if D_DESC_BUILT(SENTENCE, CONTENTS)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_CONTENTS,
                D_DESC_SLOT_WITH,
                D_CONTAINER_DESC_REG_IF_NAMES,
                0u,
                dj_internal_container_desc_ops_names),
#endif
    D_CONTAINER_DESC_ROOM_UNIT
#if D_DESC_BUILT(SENTENCE, HEALTH)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_REMARK,
                D_CONTAINER_DESC_REG_IF_NAMELESS,
                0u,
                dj_internal_container_desc_ops_nameless),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                D_CONTAINER_DESC_REG_IF_ROW_SIZE,
                0u,
                dj_internal_container_desc_ops_row_size),
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_CONTAINER_DESC_REG_IF_ANY_CASE,
                0u,
                dj_internal_container_desc_ops_any_case),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_CONTAINER_DESC_REG_IF_SORTED,
                0u,
                dj_internal_container_desc_ops_sorted),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_CONTAINER_DESC_REG_IF_STATIC,
                0u,
                dj_internal_container_desc_ops_static),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_CONTAINER_DESC_REG_IF_FREES,
                0u,
                dj_internal_container_desc_ops_frees),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_container_desc_registry_fields[] =
{
    D_CONTAINER_DESC_SEEN("count", "rows", D_DESC_LAYER_CONTENTS, 0u),
    D_CONTAINER_DESC_SEEN("capacity", "room for rows", D_DESC_LAYER_COST, 1u),
    D_CONTAINER_DESC_SEEN("row_size",
                          "a row in bytes",
                          D_DESC_LAYER_COST,
                          2u),
    D_CONTAINER_DESC_SEEN("name_count", "names", D_DESC_LAYER_CONTENTS, 1u),
    D_CONTAINER_DESC_SEEN("name_capacity",
                          "room for names",
                          D_DESC_LAYER_COST,
                          2u),
    D_CONTAINER_DESC_SEEN("frozen", "frozen", D_DESC_LAYER_STATE, 0u),
    D_CONTAINER_DESC_SEEN("sorted",
                          "rows in key order",
                          D_DESC_LAYER_POLICY,
                          2u),
    D_CONTAINER_DESC_SEEN("ignores_case",
                          "names ignore case",
                          D_DESC_LAYER_POLICY,
                          2u),
    D_CONTAINER_DESC_SEEN("static_rows",
                          "static rows",
                          D_DESC_LAYER_POLICY,
                          2u),
    D_CONTAINER_DESC_SEEN("frees_rows",
                          "frees what a row holds",
                          D_DESC_LAYER_POLICY,
                          2u),
    D_CONTAINER_DESC_SEEN("batch",
                          "a batch that fails",
                          D_DESC_LAYER_POLICY,
                          3u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_registry =
{
    "registry",
    "registry",
    D_DESC_UNITS_TABLE(dj_internal_container_desc_registry_units),
    D_DESC_FIELDS_TABLE(dj_internal_container_desc_registry_fields),
    d_internal_container_desc_reg_plan,
    d_internal_container_desc_reg_read,
    d_internal_container_desc_reg_contents
};


//==============================================================================
// 3.  AN ENUM MAP
//==============================================================================

/**
 * @brief An enum map's plan: its count and its room.
 *
 * @param[in] _object  the map described, a struct dj_min_enum_map.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_container_desc_enum_map_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_min_enum_map* const map =
        (const struct dj_min_enum_map*)_object;

    return d_internal_container_desc_sizes(map->count,
                                           map->capacity,
                                           _ring);
}

/**
 * @brief Reads one of an enum map's fields.
 *
 * @param[in] _object  the map described, a struct dj_min_enum_map.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_container_desc_enum_map_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_min_enum_map* const map =
        (const struct dj_min_enum_map*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_CONTAINER_DESC_COUNT:
            return d_ostream_value_size(map->count);
        case D_CONTAINER_DESC_CAPACITY:
            return d_ostream_value_size(map->capacity);
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief An enum map's contents: its keys, a list, in the map's order. What a
 *        key's pointer is to, the map does not know.
 *
 * @param[in]     _object  the map described, a struct dj_min_enum_map.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_container_desc_enum_map_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_min_enum_map* const map     =
        (const struct dj_min_enum_map*)_object;
    int                                 stopped = 0;

    // no level for the keys
    if (d_desc_enter_list(_sink,
                          "keys",
                          "keys") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each key, until the sink stops
    for (size_t index = 0u;
         ( (map->entries != NULL)  &&
           (index < map->count)    &&
           (stopped == 0) );
         ++index)
    {
        stopped = d_desc_emit(_sink,
                              "key",
                              NULL,
                              d_ostream_value_long(
                                  (long)map->entries[index].key),
                              D_DESC_LAYER_CONTENTS,
                              0u,
                              D_DESC_TRUTH_OBSERVED);
    }

    d_desc_leave(_sink);

    return ( (stopped != 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_container_desc_ops_enum_map[] =
    { D_DESC_T("enum map"), D_DESC_END };
#if D_DESC_BUILT(LINE, CONTENTS)
static const struct dj_desc_op dj_internal_container_desc_ops_entries[] =
    { D_DESC_F(D_CONTAINER_DESC_COUNT), D_DESC_T(" "),
      D_DESC_WORDS("entry", "entries"), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_container_desc_enum_map_units[] =
{
    D_CONTAINER_DESC_EMPTY_UNIT
    D_CONTAINER_DESC_NOUN_UNIT(dj_internal_container_desc_ops_enum_map)
    D_CONTAINER_DESC_COUNT_UNIT(dj_internal_container_desc_ops_entries)
    D_CONTAINER_DESC_ROOM_UNIT
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_container_desc_enum_map_fields[] =
{
    D_CONTAINER_DESC_SEEN("count", "entries", D_DESC_LAYER_CONTENTS, 0u),
    D_CONTAINER_DESC_SEEN("capacity",
                          "room for entries",
                          D_DESC_LAYER_COST,
                          1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_min_enum_map =
{
    "min_enum_map",
    "enum map",
    D_DESC_UNITS_TABLE(dj_internal_container_desc_enum_map_units),
    D_DESC_FIELDS_TABLE(dj_internal_container_desc_enum_map_fields),
    d_internal_container_desc_enum_map_plan,
    d_internal_container_desc_enum_map_read,
    d_internal_container_desc_enum_map_contents
};


//==============================================================================
// 4.  A POINTER VECTOR
//==============================================================================

/**
 * @brief A pointer vector's plan: its count and its room.
 *
 * @param[in] _object  the vector described, a struct dj_ptr_vector.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_container_desc_ptr_vector_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_ptr_vector* const vector =
        (const struct dj_ptr_vector*)_object;

    return d_internal_container_desc_sizes(vector->count,
                                           vector->capacity,
                                           _ring);
}

/**
 * @brief Reads one of a pointer vector's fields.
 *
 * @param[in] _object  the vector described, a struct dj_ptr_vector.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_container_desc_ptr_vector_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_ptr_vector* const vector =
        (const struct dj_ptr_vector*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_CONTAINER_DESC_COUNT:
            return d_ostream_value_size(vector->count);
        case D_CONTAINER_DESC_CAPACITY:
            return d_ostream_value_size(vector->capacity);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_container_desc_ops_ptr_vector[] =
    { D_DESC_T("pointer vector"), D_DESC_END };
#if D_DESC_BUILT(LINE, CONTENTS)
static const struct dj_desc_op dj_internal_container_desc_ops_pointers[] =
    { D_DESC_F(D_CONTAINER_DESC_COUNT), D_DESC_T(" pointer"), D_DESC_PL,
      D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_container_desc_ptr_vector_units[] =
{
    D_CONTAINER_DESC_EMPTY_UNIT
    D_CONTAINER_DESC_NOUN_UNIT(dj_internal_container_desc_ops_ptr_vector)
    D_CONTAINER_DESC_COUNT_UNIT(dj_internal_container_desc_ops_pointers)
    D_CONTAINER_DESC_ROOM_UNIT
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field
    dj_internal_container_desc_ptr_vector_fields[] =
{
    D_CONTAINER_DESC_SEEN("count", "pointers", D_DESC_LAYER_CONTENTS, 0u),
    D_CONTAINER_DESC_SEEN("capacity",
                          "room for pointers",
                          D_DESC_LAYER_COST,
                          1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_ptr_vector =
{
    "ptr_vector",
    "pointer vector",
    D_DESC_UNITS_TABLE(dj_internal_container_desc_ptr_vector_units),
    D_DESC_FIELDS_TABLE(dj_internal_container_desc_ptr_vector_fields),
    d_internal_container_desc_ptr_vector_plan,
    d_internal_container_desc_ptr_vector_read,
    NULL
};

#endif  // D_INTERNAL_DESC_OF_CONTAINER


//==============================================================================
// 5.  LAYOUT
//==============================================================================

/*
d_desc_of_container_layout
  The containers' layout rows as this library was built: the header's table,
compiled with the library's knobs.
*/
size_t
d_desc_of_container_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_container_layout_here(_rows);
}
