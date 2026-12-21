/*******************************************************************************
* djinterp [desc]                                                     mem_desc.c
*
*   desc's describers of memory's types: for each, its plan, its reader,
* its units and its field list; and the layout rows as this library was
* built. A describer reads fields only, so this unit calls none of
* memory's functions; the records of the fields it reads are in the
* header, so that a program compiles them with its own knobs too.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/mem_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/mem_desc.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t

#if D_INTERNAL_DESC_OF_MEMORY


//==============================================================================
// 1.  COMMON
//==============================================================================

/**
 * @brief A dj_mem_size as a stream value, whatever its width.
 *
 * @note Two shifts of 16, so a 32-bit size shifts to 0, never too far.
 *
 * @param[in] _value  the size.
 * @return the size as an unsigned stream value.
 */
static
struct dj_ostream_value
d_internal_mem_desc_size(
    dj_mem_size _value
)
{
    struct dj_ostream_value value = d_ostream_value_size(0u);

    value.low  = (uint32_t)(_value & 0xFFFFFFFFu);
    value.high = (uint32_t)(((_value >> 16) >> 16) & 0xFFFFFFFFu);

    return value;
}

/**
 * @brief A dj_pool_index as a stream value, as d_internal_mem_desc_size makes
 *        a size one.
 *
 * @param[in] _value  the index.
 * @return the index as an unsigned stream value.
 */
static
struct dj_ostream_value
d_internal_mem_desc_index(
    dj_pool_index _value
)
{
    struct dj_ostream_value value = d_ostream_value_size(0u);

    value.low  = (uint32_t)(_value & 0xFFFFFFFFu);
    value.high = (uint32_t)(((_value >> 16) >> 16) & 0xFFFFFFFFu);

    return value;
}

#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)

/**
 * @brief A source's name.
 *
 * @param[in] _source  the source.
 * @return the name, static; null for an unset source or an unnamed one.
 */
static
const char*
d_internal_mem_desc_source_name(
    const struct dj_mem_source* _source
)
{
    // a source with a vtable: its name
    if (_source->vtable != NULL)
    {
        return _source->vtable->name;
    }

    return NULL;
}

#else  // !(D_INTERNAL_MEM_SOURCE_NAMED == 1)

/**
 * @brief A source's name, which this build's sources do not carry.
 *
 * @param[in] _source  the source.
 * @return null.
 */
static
const char*
d_internal_mem_desc_source_name(
    const struct dj_mem_source* _source
)
{
    (void)_source;

    return NULL;
}

#endif  // D_INTERNAL_MEM_SOURCE_NAMED == 1

#if (D_INTERNAL_MEM_STATS == 1)
/**
 * @brief An allocator's tally as its contents: the tally's facts, one level
 *        down, under "stats".
 *
 * @param[in]     _stats  the tally.
 * @param[in,out] _sink   the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_mem_desc_stats_contents(
    const struct dj_mem_stats* _stats,
    struct dj_desc_sink*       _sink
)
{
    // no level for the tally
    if (d_desc_enter(_sink,
                     "stats",
                     "allocation tally") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    int stopped = d_desc_facts(&dj_desc_type_dj_mem_stats,
                               _stats,
                               _sink);
    d_desc_leave(_sink);

    return ( (stopped > 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}
#endif  // D_INTERNAL_MEM_STATS

// the op array three types share
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
#endif


//==============================================================================
// 2.  THE ALLOCATION TALLY
//==============================================================================

// D_MEM_DESC_STATS_BYTES_LIVE
//   constant: the tally's live bytes, field 0 of its field list.
#define D_MEM_DESC_STATS_BYTES_LIVE  0u

// D_MEM_DESC_STATS_LIVE_COUNT
//   constant: the tally's live allocations, field 1 of its field list.
#define D_MEM_DESC_STATS_LIVE_COUNT  1u

// D_MEM_DESC_STATS_RESERVED
//   constant: the tally's bytes reserved, field 2 of its field list.
#define D_MEM_DESC_STATS_RESERVED  2u

// D_MEM_DESC_STATS_COMMITTED
//   constant: the tally's bytes committed, field 3 of its field list.
#define D_MEM_DESC_STATS_COMMITTED  3u

// D_MEM_DESC_STATS_ACQUIRES
//   constant: the tally's acquires, field 4 of its field list.
#define D_MEM_DESC_STATS_ACQUIRES  4u

// D_MEM_DESC_STATS_RELEASES
//   constant: the tally's releases, field 5 of its field list.
#define D_MEM_DESC_STATS_RELEASES  5u

// D_MEM_DESC_STATS_UPSTREAM
//   constant: the tally's upstream requests, field 6 of its field list.
#define D_MEM_DESC_STATS_UPSTREAM  6u

// D_MEM_DESC_STATS_PEAK_BYTES
//   constant: the tally's peak live bytes, when the peaks are kept, field 7 of
// its field list.
#define D_MEM_DESC_STATS_PEAK_BYTES  7u

// D_MEM_DESC_STATS_PEAK_COUNT
//   constant: the tally's peak live allocations, when the peaks are kept, field
// 8 of its field list.
#define D_MEM_DESC_STATS_PEAK_COUNT  8u

// D_MEM_DESC_STATS_IF_IDLE
//   constant: the tally's plan bit for one that has acquired nothing and
// reserved nothing, at the line.
#define D_MEM_DESC_STATS_IF_IDLE  (1u << 0)

/**
 * @brief The tally's plan: idle, when nothing is acquired and nothing
 *        reserved.
 *
 * @param[in] _object  the tally described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_mem_desc_stats_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_mem_stats* stats = (const struct dj_mem_stats*)_object;

    // at the line: a tally of nothing
    if ( (_ring >= D_DESC_RING_LINE)   &&
         (stats->acquire_count == 0u)  &&
         (stats->bytes_reserved == 0u) )
    {
        return D_MEM_DESC_STATS_IF_IDLE;
    }

    return 0u;
}

#if (D_INTERNAL_MEM_STATS_PEAK == 1)

/**
 * @brief Reads one of the tally's peaks.
 *
 * @param[in] _stats  the tally.
 * @param[in] _field  the field's index in the field list.
 * @return the peak's value; none for a field that is not a peak.
 */
static
struct dj_ostream_value
d_internal_mem_desc_stats_peak(
    const struct dj_mem_stats* _stats,
    uint32_t                   _field
)
{
    // the field, by its number
    switch (_field)
    {
        case D_MEM_DESC_STATS_PEAK_BYTES:
            return d_internal_mem_desc_size(_stats->peak_bytes_live);
        case D_MEM_DESC_STATS_PEAK_COUNT:
            return d_internal_mem_desc_size(_stats->peak_live_count);
        default:
            return d_ostream_value_none();
    }
}

#else  // !(D_INTERNAL_MEM_STATS_PEAK == 1)

/**
 * @brief Reads one of the tally's peaks, which this build does not keep.
 *
 * @param[in] _stats  the tally.
 * @param[in] _field  the field's index in the field list.
 * @return none.
 */
static
struct dj_ostream_value
d_internal_mem_desc_stats_peak(
    const struct dj_mem_stats* _stats,
    uint32_t                   _field
)
{
    (void)_stats;
    (void)_field;

    return d_ostream_value_none();
}

#endif  // D_INTERNAL_MEM_STATS_PEAK == 1

/**
 * @brief Reads one of the tally's fields.
 *
 * @note The live count is acquires less releases, and 0 should a tally have
 *       more releases than acquires.
 *
 * @param[in] _object  the tally described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_mem_desc_stats_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_mem_stats* stats = (const struct dj_mem_stats*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_MEM_DESC_STATS_BYTES_LIVE:
            return d_internal_mem_desc_size(stats->bytes_live);
        case D_MEM_DESC_STATS_LIVE_COUNT:
            return d_internal_mem_desc_size(
                       (stats->acquire_count >= stats->release_count)
                           ? (dj_mem_size)(stats->acquire_count -
                                           stats->release_count)
                           : (dj_mem_size)0u);
        case D_MEM_DESC_STATS_RESERVED:
            return d_internal_mem_desc_size(stats->bytes_reserved);
        case D_MEM_DESC_STATS_COMMITTED:
            return d_internal_mem_desc_size(stats->bytes_committed);
        case D_MEM_DESC_STATS_ACQUIRES:
            return d_internal_mem_desc_size(stats->acquire_count);
        case D_MEM_DESC_STATS_RELEASES:
            return d_internal_mem_desc_size(stats->release_count);
        case D_MEM_DESC_STATS_UPSTREAM:
            return d_internal_mem_desc_size(stats->upstream_count);
        default:
            return d_internal_mem_desc_stats_peak(stats,
                                                  _field);
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_unused[] =
    { D_DESC_T("unused"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_stats_live[] =
    { D_DESC_F(D_MEM_DESC_STATS_BYTES_LIVE), D_DESC_T(" live byte"),
      D_DESC_PL, D_DESC_T(" in "), D_DESC_F(D_MEM_DESC_STATS_LIVE_COUNT),
      D_DESC_T(" allocation"), D_DESC_PL, D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, COST)
static const struct dj_desc_op dj_internal_mem_desc_ops_stats_reserved[] =
    { D_DESC_T("It reserved "), D_DESC_F(D_MEM_DESC_STATS_RESERVED),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_T(" in "),
      D_DESC_F(D_MEM_DESC_STATS_UPSTREAM), D_DESC_T(" upstream request"),
      D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_mem_desc_ops_stats_calls[] =
    { D_DESC_T("It counted "), D_DESC_F(D_MEM_DESC_STATS_ACQUIRES),
      D_DESC_T(" acquire"), D_DESC_PL, D_DESC_T(" and "),
      D_DESC_F(D_MEM_DESC_STATS_RELEASES), D_DESC_T(" release"),
      D_DESC_PL, D_DESC_T("."), D_DESC_END };
#if (D_INTERNAL_MEM_STATS_PEAK == 1)
static const struct dj_desc_op dj_internal_mem_desc_ops_stats_peak[] =
    { D_DESC_T("At its peak, "), D_DESC_F(D_MEM_DESC_STATS_PEAK_BYTES),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_T(" "),
      D_DESC_WORDS("was",
                   "were"), D_DESC_T(" live."), D_DESC_END };
#endif
#endif
static const struct dj_desc_op dj_internal_mem_desc_ops_tally[] =
    { D_DESC_T("allocation tally"), D_DESC_END };

static const struct dj_desc_unit dj_internal_mem_desc_stats_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_MEM_DESC_STATS_IF_IDLE,
                0u,
                dj_internal_mem_desc_ops_unused),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_mem_desc_ops_tally),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_MEM_DESC_STATS_IF_IDLE,
                dj_internal_mem_desc_ops_stats_live),
#endif
#if D_DESC_BUILT(SENTENCE, COST)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                D_MEM_DESC_STATS_IF_IDLE,
                dj_internal_mem_desc_ops_stats_reserved),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                D_MEM_DESC_STATS_IF_IDLE,
                dj_internal_mem_desc_ops_stats_calls),
#if (D_INTERNAL_MEM_STATS_PEAK == 1)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                D_MEM_DESC_STATS_IF_IDLE,
                dj_internal_mem_desc_ops_stats_peak),
#endif
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_mem_desc_stats_fields[] =
{
    D_DESC_FIELD("bytes_live",
                 "live bytes",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("live_count",
                 "allocations",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("bytes_reserved",
                 "bytes reserved",
                 D_DESC_LAYER_COST,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("bytes_committed",
                 "bytes committed",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("acquire_count",
                 "acquires",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("release_count",
                 "releases",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("upstream_count",
                 "upstream requests",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED)
#if (D_INTERNAL_MEM_STATS_PEAK == 1)
    ,
    D_DESC_FIELD("peak_bytes_live",
                 "peak live bytes",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("peak_live_count",
                 "peak allocations",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED)
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_mem_stats =
{
    "mem_stats",
    "allocation tally",
    D_DESC_UNITS_TABLE(dj_internal_mem_desc_stats_units),
    D_DESC_FIELDS_TABLE(dj_internal_mem_desc_stats_fields),
    d_internal_mem_desc_stats_plan,
    d_internal_mem_desc_stats_read,
    NULL
};


//==============================================================================
// 3.  THE MEMORY BLOCK
//==============================================================================

// D_MEM_DESC_BLOCK_SIZE
//   constant: a block's size in bytes, field 0 of its field list.
#define D_MEM_DESC_BLOCK_SIZE  0u

// D_MEM_DESC_BLOCK_IF_EMPTY
//   constant: a block's plan bit for one with no memory or no bytes, at the
// line.
#define D_MEM_DESC_BLOCK_IF_EMPTY  (1u << 0)

/**
 * @brief A block's plan: empty, when it has no bytes or no address.
 *
 * @param[in] _object  the block described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_mem_desc_block_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_mem_block* block = (const struct dj_mem_block*)_object;

    // at the line: a block of nothing
    if ( (_ring >= D_DESC_RING_LINE) &&
         ( (block->ptr == NULL) ||
           (block->size == 0u) ) )
    {
        return D_MEM_DESC_BLOCK_IF_EMPTY;
    }

    return 0u;
}

/**
 * @brief Reads a block's size; a block without an address has none.
 *
 * @param[in] _object  the block described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_mem_desc_block_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_mem_block* block = (const struct dj_mem_block*)_object;

    // its size
    if (_field == D_MEM_DESC_BLOCK_SIZE)
    {
        return d_internal_mem_desc_size((block->ptr != NULL) ? block->size
                                                             : 0u);
    }

    return d_ostream_value_none();
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_block_bytes[] =
    { D_DESC_F(D_MEM_DESC_BLOCK_SIZE), D_DESC_T(" byte"), D_DESC_PL,
      D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_mem_desc_ops_block[] =
    { D_DESC_T("memory block"), D_DESC_END };

static const struct dj_desc_unit dj_internal_mem_desc_block_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_MEM_DESC_BLOCK_IF_EMPTY,
                0u,
                dj_internal_mem_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_mem_desc_ops_block),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_MEM_DESC_BLOCK_IF_EMPTY,
                dj_internal_mem_desc_ops_block_bytes),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_mem_desc_block_fields[] =
{
    D_DESC_FIELD("size",
                 "bytes",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_mem_block =
{
    "mem_block",
    "memory block",
    D_DESC_UNITS_TABLE(dj_internal_mem_desc_block_units),
    D_DESC_FIELDS_TABLE(dj_internal_mem_desc_block_fields),
    d_internal_mem_desc_block_plan,
    d_internal_mem_desc_block_read,
    NULL
};


//==============================================================================
// 4.  THE MEMORY SOURCE
//==============================================================================

// D_MEM_DESC_SOURCE_SET
//   constant: a source's set, whether it has a vtable, field 0 of its field
// list.
#define D_MEM_DESC_SOURCE_SET  0u

// D_MEM_DESC_SOURCE_NAME
//   constant: a source's name, field 1 of its field list.
#define D_MEM_DESC_SOURCE_NAME  1u

// D_MEM_DESC_SOURCE_REALLOCATES
//   constant: a source's reallocates, whether it grows a block in place, field
// 2 of its field list.
#define D_MEM_DESC_SOURCE_REALLOCATES  2u

// D_MEM_DESC_SOURCE_IF_UNSET
//   constant: a source's plan bit for one with no vtable, which the configured
// default stands in for, at the line.
#define D_MEM_DESC_SOURCE_IF_UNSET  (1u << 0)

// D_MEM_DESC_SOURCE_IF_NAMED
//   constant: a source's plan bit for one with a name, at the line.
#define D_MEM_DESC_SOURCE_IF_NAMED  (1u << 1)

// D_MEM_DESC_SOURCE_IF_REALLOC
//   constant: a source's plan bit for one that grows a block in place, at the
// sentence.
#define D_MEM_DESC_SOURCE_IF_REALLOC  (1u << 2)

/**
 * @brief Whether the source grows a block in place itself, rather than by the
 *        emulation.
 *
 * @param[in] _source  the source.
 * @return 1 when the slot is built and this source fills it; else 0.
 */
static
int
d_internal_mem_desc_source_reallocates(
    const struct dj_mem_source* _source
)
{
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    return ( (_source->vtable != NULL) &&
             (_source->vtable->reallocate != NULL) ) ? 1 : 0;
#else
    (void)_source;

    return 0;
#endif
}

/**
 * @brief A source's plan: unset at the line; named and reallocating at the
 *        ring that says so.
 *
 * @param[in] _object  the source described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_mem_desc_source_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_mem_source* source = (const struct dj_mem_source*)_object;
    uint32_t                    bits   = 0u;

    // at the line: unset, or named
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (source->vtable == NULL) ? D_MEM_DESC_SOURCE_IF_UNSET : 0u;
        bits |= (d_internal_mem_desc_source_name(source) != NULL)
                    ? D_MEM_DESC_SOURCE_IF_NAMED : 0u;
    }

    // at the sentence: one that reallocates
    if ( (_ring >= D_DESC_RING_SENTENCE) &&
         (d_internal_mem_desc_source_reallocates(source) != 0) )
    {
        bits |= D_MEM_DESC_SOURCE_IF_REALLOC;
    }

    return bits;
}

/**
 * @brief Reads one of a source's fields; an unnamed source's name is none.
 *
 * @param[in] _object  the source described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_mem_desc_source_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_mem_source* source = (const struct dj_mem_source*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_MEM_DESC_SOURCE_SET:
            return d_ostream_value_bool((source->vtable != NULL) ? 1 : 0);
        case D_MEM_DESC_SOURCE_NAME:
            return d_ostream_value_text(
                       d_internal_mem_desc_source_name(source));
        case D_MEM_DESC_SOURCE_REALLOCATES:
            return d_ostream_value_bool(
                       d_internal_mem_desc_source_reallocates(source));
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_unset[] =
    { D_DESC_T("unset"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_mem_desc_ops_source_named[] =
    { D_DESC_T("named "), D_DESC_F(D_MEM_DESC_SOURCE_NAME), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_source_default[] =
    { D_DESC_T("The configured default stands in for it."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_mem_desc_ops_source_realloc[] =
    { D_DESC_T("It can grow a block in place."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_mem_desc_ops_source[] =
    { D_DESC_T("memory source"), D_DESC_END };

static const struct dj_desc_unit dj_internal_mem_desc_source_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_MEM_DESC_SOURCE_IF_UNSET,
                0u,
                dj_internal_mem_desc_ops_unset),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_mem_desc_ops_source),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_MEM_DESC_SOURCE_IF_NAMED,
                0u,
                dj_internal_mem_desc_ops_source_named),
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_SOURCE_IF_UNSET,
                0u,
                dj_internal_mem_desc_ops_source_default),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_SOURCE_IF_REALLOC,
                0u,
                dj_internal_mem_desc_ops_source_realloc),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_mem_desc_source_fields[] =
{
    D_DESC_FIELD("set",
                 "set",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("name",
                 "named",
                 D_DESC_LAYER_IDENTITY,
                 0u,
                 D_DESC_TRUTH_IMPLEMENTATION),
    D_DESC_FIELD("reallocates",
                 "grows in place",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_mem_source =
{
    "mem_source",
    "memory source",
    D_DESC_UNITS_TABLE(dj_internal_mem_desc_source_units),
    D_DESC_FIELDS_TABLE(dj_internal_mem_desc_source_fields),
    d_internal_mem_desc_source_plan,
    d_internal_mem_desc_source_read,
    NULL
};


//==============================================================================
// 5.  THE ARENA
//==============================================================================

// D_MEM_DESC_ARENA_USED
//   constant: an arena's bytes used, field 0 of its field list.
#define D_MEM_DESC_ARENA_USED  0u

// D_MEM_DESC_ARENA_CAPACITY
//   constant: an arena's capacity in bytes, field 1 of its field list.
#define D_MEM_DESC_ARENA_CAPACITY  1u

// D_MEM_DESC_ARENA_REGIONS
//   constant: an arena's regions, field 2 of its field list.
#define D_MEM_DESC_ARENA_REGIONS  2u

// D_MEM_DESC_ARENA_MAX
//   constant: an arena's max_bytes, its bound, field 3 of its field list.
#define D_MEM_DESC_ARENA_MAX  3u

// D_MEM_DESC_ARENA_ALIGN
//   constant: an arena's alignment, field 4 of its field list.
#define D_MEM_DESC_ARENA_ALIGN  4u

// D_MEM_DESC_ARENA_NEXT
//   constant: an arena's next region's size, field 5 of its field list.
#define D_MEM_DESC_ARENA_NEXT  5u

// D_MEM_DESC_ARENA_FIXED
//   constant: an arena's fixed, whether its regions are of one size, field 6 of
// its field list.
#define D_MEM_DESC_ARENA_FIXED  6u

// D_MEM_DESC_ARENA_FOREIGN
//   constant: an arena's caller_buffer, whether it lies over a caller's buffer,
// field 7 of its field list.
#define D_MEM_DESC_ARENA_FOREIGN  7u

// D_MEM_DESC_ARENA_GROWTH
//   constant: an arena's growth, field 8 of its field list.
#define D_MEM_DESC_ARENA_GROWTH  8u

// D_MEM_DESC_ARENA_SOURCE
//   constant: an arena's source, field 9 of its field list.
#define D_MEM_DESC_ARENA_SOURCE  9u

// D_MEM_DESC_ARENA_IF_EMPTY
//   constant: an arena's plan bit for one with nothing used, at the line.
#define D_MEM_DESC_ARENA_IF_EMPTY  (1u << 0)

// D_MEM_DESC_ARENA_IF_CHAINED
//   constant: an arena's plan bit for one of more than one region, at the line.
#define D_MEM_DESC_ARENA_IF_CHAINED  (1u << 1)

// D_MEM_DESC_ARENA_IF_FIXED
//   constant: an arena's plan bit for one whose regions are of one size, at the
// sentence.
#define D_MEM_DESC_ARENA_IF_FIXED  (1u << 2)

// D_MEM_DESC_ARENA_IF_FOREIGN
//   constant: an arena's plan bit for one over a caller's buffer, at the
// sentence.
#define D_MEM_DESC_ARENA_IF_FOREIGN  (1u << 3)

// D_MEM_DESC_ARENA_IF_BOUNDED
//   constant: an arena's plan bit for one with a bound, at the sentence.
#define D_MEM_DESC_ARENA_IF_BOUNDED  (1u << 4)

// D_MEM_DESC_ARENA_IF_NAMED
//   constant: an arena's plan bit for one whose own source has a name, at the
// sentence.
#define D_MEM_DESC_ARENA_IF_NAMED  (1u << 5)

// how a growth is written: enum dj_arena_growth's order
static const char* const dj_internal_mem_desc_growth_names[] =
{
    "fixed", "linear", "exponential"
};

// D_MEM_DESC_GROWTH_TRUTH
//   constant: the truth of an arena's growth: observed where each arena's may
// differ, else the build's.
#if (D_INTERNAL_ARENA_GROWTH_RUNTIME == 1)
    #define D_MEM_DESC_GROWTH_TRUTH  D_DESC_TRUTH_OBSERVED
#else
    #define D_MEM_DESC_GROWTH_TRUTH  D_DESC_TRUTH_BUILD
#endif

/**
 * @brief The payload bytes the arena has handed out, every region's.
 *
 * @note A walk where regions chain.
 *
 * @param[in] _arena  the arena.
 * @return the bytes.
 */
static
dj_mem_size
d_internal_mem_desc_arena_used(
    const struct dj_arena* _arena
)
{
    const struct dj_arena_region* region = _arena->head;
    dj_mem_size                   total  = 0u;

    // each region's used bytes
    while (region != NULL)
    {
        total = (dj_mem_size)(total + region->used);
#if (D_INTERNAL_ARENA_CHAIN == 1)
        region = region->next;
#else
        region = NULL;
#endif
    }

    return total;
}

/**
 * @brief The regions the arena holds.
 *
 * @param[in] _arena  the arena.
 * @return its count where regions chain; else 1 for its one region, or 0
 *         before it has one.
 */
static
dj_mem_size
d_internal_mem_desc_arena_regions(
    const struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    return _arena->region_count;
#else
    return (_arena->head != NULL) ? (dj_mem_size)1u : (dj_mem_size)0u;
#endif
}

/**
 * @brief Whether the arena will never obtain another region.
 *
 * @param[in] _arena  the arena.
 * @return 1 when it says so, or the build cannot chain; else 0.
 */
static
int
d_internal_mem_desc_arena_fixed(
    const struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    return ((_arena->flags & D_ARENA_FLAG_FIXED) != 0u) ? 1 : 0;
#else
    (void)_arena;

    return 1;
#endif
}

/**
 * @brief How the arena sizes its next region.
 *
 * @param[in] _arena  the arena.
 * @return the growth's name as a stream value: the arena's own where arenas
 *         may differ, else the build's; none for a growth past the names.
 */
static
struct dj_ostream_value
d_internal_mem_desc_arena_growth(
    const struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_GROWTH_RUNTIME == 1)
    unsigned growth = (unsigned)_arena->growth;
#else
    unsigned growth = (unsigned)D_CFG_ARENA_GROWTH;

    (void)_arena;
#endif

    return (growth < 3u)
               ? d_ostream_value_text(dj_internal_mem_desc_growth_names[growth])
               : d_ostream_value_none();
}

/**
 * @brief An arena's plan: its state at the line, its policies at the sentence,
 *        and where its regions come from at the detail, unless its one region
 *        is a caller's buffer.
 *
 * @param[in] _object  the arena described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_mem_desc_arena_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_arena* arena = (const struct dj_arena*)_object;
    uint32_t               bits  = 0u;

    // at the line: empty, or chained
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (d_internal_mem_desc_arena_used(arena) == 0u)
                    ? D_MEM_DESC_ARENA_IF_EMPTY : 0u;
        bits |= (d_internal_mem_desc_arena_regions(arena) > 1u)
                    ? D_MEM_DESC_ARENA_IF_CHAINED : 0u;
    }

    // at the sentence: fixed, foreign, or bounded
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (d_internal_mem_desc_arena_fixed(arena) != 0)
                    ? D_MEM_DESC_ARENA_IF_FIXED : 0u;
        bits |= ((arena->flags & D_ARENA_FLAG_FOREIGN_HEAD) != 0u)
                    ? D_MEM_DESC_ARENA_IF_FOREIGN : 0u;
        bits |= (arena->max_bytes != 0u) ? D_MEM_DESC_ARENA_IF_BOUNDED : 0u;
    }

    // a caller's buffer is its one region, whatever its source is
    if ( (_ring >= D_DESC_RING_DETAILED)                     &&
         ((arena->flags & D_ARENA_FLAG_FOREIGN_HEAD) == 0u)  &&
         (d_internal_mem_desc_source_name(&arena->source) != NULL) )
    {
        bits |= D_MEM_DESC_ARENA_IF_NAMED;
    }

    return bits;
}

/**
 * @brief Reads one of an arena's fields.
 *
 * @param[in] _object  the arena described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_mem_desc_arena_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_arena* arena = (const struct dj_arena*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_MEM_DESC_ARENA_USED:
            return d_internal_mem_desc_size(
                       d_internal_mem_desc_arena_used(arena));
        case D_MEM_DESC_ARENA_CAPACITY:
            return d_internal_mem_desc_size(arena->capacity);
        case D_MEM_DESC_ARENA_REGIONS:
            return d_internal_mem_desc_size(
                       d_internal_mem_desc_arena_regions(arena));
        case D_MEM_DESC_ARENA_MAX:
            return d_internal_mem_desc_size(arena->max_bytes);
        case D_MEM_DESC_ARENA_ALIGN:
            return d_internal_mem_desc_size(arena->align);
        case D_MEM_DESC_ARENA_NEXT:
            return d_internal_mem_desc_size(arena->next_bytes);
        case D_MEM_DESC_ARENA_FIXED:
            return d_ostream_value_bool(d_internal_mem_desc_arena_fixed(arena));
        case D_MEM_DESC_ARENA_FOREIGN:
            return d_ostream_value_bool(
                ((arena->flags & D_ARENA_FLAG_FOREIGN_HEAD) != 0u) ? 1 : 0);
        case D_MEM_DESC_ARENA_GROWTH:
            return d_internal_mem_desc_arena_growth(arena);
        case D_MEM_DESC_ARENA_SOURCE:
            return d_ostream_value_text(
                       d_internal_mem_desc_source_name(&arena->source));
        default:
            return d_ostream_value_none();
    }
}

#if (D_INTERNAL_MEM_STATS == 1)
/**
 * @brief An arena's contents: its tally, one level down.
 *
 * @param[in]     _object  the arena described.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_mem_desc_arena_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    return d_internal_mem_desc_stats_contents(
               &((const struct dj_arena*)_object)->stats,
               _sink);
}

    // D_MEM_DESC_ARENA_CONTENTS
    //   constant: an arena's contents describer, its tally one level down; NULL
    // without the tallies.
    #define D_MEM_DESC_ARENA_CONTENTS  d_internal_mem_desc_arena_contents
#else
    // D_MEM_DESC_ARENA_CONTENTS
    //   constant: NULL: without the tallies, an arena's contents are not
    // described.
    #define D_MEM_DESC_ARENA_CONTENTS  NULL
#endif  // D_INTERNAL_MEM_STATS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_used[] =
    { D_DESC_F(D_MEM_DESC_ARENA_USED), D_DESC_T(" of "),
      D_DESC_F(D_MEM_DESC_ARENA_CAPACITY), D_DESC_T(" byte"), D_DESC_PL,
      D_DESC_T(" used"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_regions[] =
    { D_DESC_F(D_MEM_DESC_ARENA_REGIONS), D_DESC_T(" region"), D_DESC_PL,
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_mem_desc_ops_fixed_size[] =
    { D_DESC_T("fixed-size"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_max[] =
    { D_DESC_T("It may hold at most "), D_DESC_F(D_MEM_DESC_ARENA_MAX),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, PROVENANCE)
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_foreign[] =
    { D_DESC_T("over a caller's buffer"), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_next[] =
    { D_DESC_T("Its next region will be "), D_DESC_F(D_MEM_DESC_ARENA_NEXT),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_T(", by "),
      D_DESC_F(D_MEM_DESC_ARENA_GROWTH), D_DESC_T(" growth."), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_align[] =
    { D_DESC_T("Its regions are aligned to "),
      D_DESC_F(D_MEM_DESC_ARENA_ALIGN), D_DESC_T(" byte"), D_DESC_PL,
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, PROVENANCE)
static const struct dj_desc_op dj_internal_mem_desc_ops_arena_source[] =
    { D_DESC_T("Its regions come from "), D_DESC_F(D_MEM_DESC_ARENA_SOURCE),
      D_DESC_T("."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_mem_desc_ops_arena[] =
    { D_DESC_T("arena"), D_DESC_END };

static const struct dj_desc_unit dj_internal_mem_desc_arena_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_MEM_DESC_ARENA_IF_EMPTY,
                0u,
                dj_internal_mem_desc_ops_empty),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_SIZE,
                D_MEM_DESC_ARENA_IF_FIXED,
                0u,
                dj_internal_mem_desc_ops_fixed_size),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_mem_desc_ops_arena),
#if D_DESC_BUILT(SENTENCE, PROVENANCE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_COMPLEMENT,
                D_MEM_DESC_ARENA_IF_FOREIGN,
                0u,
                dj_internal_mem_desc_ops_arena_foreign),
#endif
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_MEM_DESC_ARENA_IF_EMPTY,
                dj_internal_mem_desc_ops_arena_used),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                D_MEM_DESC_ARENA_IF_CHAINED,
                0u,
                dj_internal_mem_desc_ops_arena_regions),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_ARENA_IF_BOUNDED,
                0u,
                dj_internal_mem_desc_ops_arena_max),
#endif
#if D_DESC_BUILT(DETAILED, POLICY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                0u,
                D_MEM_DESC_ARENA_IF_FIXED,
                dj_internal_mem_desc_ops_arena_next),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                0u,
                0u,
                dj_internal_mem_desc_ops_arena_align),
#endif
#if D_DESC_BUILT(DETAILED, PROVENANCE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_ARENA_IF_NAMED,
                0u,
                dj_internal_mem_desc_ops_arena_source),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_mem_desc_arena_fields[] =
{
    D_DESC_FIELD("used",
                 "bytes used",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("capacity",
                 "bytes",
                 D_DESC_LAYER_COST,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("region_count",
                 "regions",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("max_bytes",
                 "at most",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("align",
                 "alignment",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("next_bytes",
                 "next region",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("fixed",
                 "fixed-size",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("caller_buffer",
                 "over a caller's buffer",
                 D_DESC_LAYER_PROVENANCE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("growth",
                 "growth",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_MEM_DESC_GROWTH_TRUTH),
    D_DESC_FIELD("source",
                 "source",
                 D_DESC_LAYER_PROVENANCE,
                 2u,
                 D_DESC_TRUTH_IMPLEMENTATION)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_arena =
{
    "arena",
    "arena",
    D_DESC_UNITS_TABLE(dj_internal_mem_desc_arena_units),
    D_DESC_FIELDS_TABLE(dj_internal_mem_desc_arena_fields),
    d_internal_mem_desc_arena_plan,
    d_internal_mem_desc_arena_read,
    D_MEM_DESC_ARENA_CONTENTS
};


//==============================================================================
// 6.  THE POOL
//==============================================================================

// D_MEM_DESC_POOL_LIVE
//   constant: a pool's slots in use, field 0 of its field list.
#define D_MEM_DESC_POOL_LIVE  0u

// D_MEM_DESC_POOL_CAPACITY
//   constant: a pool's slots, field 1 of its field list.
#define D_MEM_DESC_POOL_CAPACITY  1u

// D_MEM_DESC_POOL_SLOT_SIZE
//   constant: a pool's bytes a slot, field 2 of its field list.
#define D_MEM_DESC_POOL_SLOT_SIZE  2u

// D_MEM_DESC_POOL_POLICY
//   constant: a pool's policy, field 3 of its field list.
#define D_MEM_DESC_POOL_POLICY  3u

// D_MEM_DESC_POOL_MAX
//   constant: a pool's max_slots, its bound, field 4 of its field list.
#define D_MEM_DESC_POOL_MAX  4u

// D_MEM_DESC_POOL_FREE
//   constant: a pool's slots to reuse, field 5 of its field list.
#define D_MEM_DESC_POOL_FREE  5u

// D_MEM_DESC_POOL_BLOCKS
//   constant: a pool's blocks, field 6 of its field list.
#define D_MEM_DESC_POOL_BLOCKS  6u

// D_MEM_DESC_POOL_PER_BLOCK
//   constant: a pool's slots a block, field 7 of its field list.
#define D_MEM_DESC_POOL_PER_BLOCK  7u

// D_MEM_DESC_POOL_STRIDE
//   constant: a pool's bytes between slots, field 8 of its field list.
#define D_MEM_DESC_POOL_STRIDE  8u

// D_MEM_DESC_POOL_ALIGN
//   constant: a pool's alignment, field 9 of its field list.
#define D_MEM_DESC_POOL_ALIGN  9u

// D_MEM_DESC_POOL_SOURCE
//   constant: a pool's source, field 10 of its field list.
#define D_MEM_DESC_POOL_SOURCE  10u

// D_MEM_DESC_POOL_IF_EMPTY
//   constant: a pool's plan bit for one with no slot in use, at the line.
#define D_MEM_DESC_POOL_IF_EMPTY  (1u << 0)

// D_MEM_DESC_POOL_IF_FULL
//   constant: a pool's plan bit for one at its bound, at the line.
#define D_MEM_DESC_POOL_IF_FULL  (1u << 1)

// D_MEM_DESC_POOL_IF_MONOTONIC
//   constant: a pool's plan bit for the monotonic policy, at the sentence.
#define D_MEM_DESC_POOL_IF_MONOTONIC  (1u << 2)

// D_MEM_DESC_POOL_IF_FREE_LIST
//   constant: a pool's plan bit for the free-list policy, at the sentence.
#define D_MEM_DESC_POOL_IF_FREE_LIST  (1u << 3)

// D_MEM_DESC_POOL_IF_GENERATIONAL
//   constant: a pool's plan bit for the generational policy, at the sentence.
#define D_MEM_DESC_POOL_IF_GENERATIONAL  (1u << 4)

// D_MEM_DESC_POOL_IF_BOUNDED
//   constant: a pool's plan bit for one with a bound, at the sentence.
#define D_MEM_DESC_POOL_IF_BOUNDED  (1u << 5)

// D_MEM_DESC_POOL_IF_REUSE
//   constant: a pool's plan bit for one with slots to reuse, at the detail.
#define D_MEM_DESC_POOL_IF_REUSE  (1u << 6)

// D_MEM_DESC_POOL_IF_BLOCKS
//   constant: a pool's plan bit for one with blocks, at the detail.
#define D_MEM_DESC_POOL_IF_BLOCKS  (1u << 7)

// D_MEM_DESC_POOL_IF_NAMED
//   constant: a pool's plan bit for one whose source has a name, at the detail.
#define D_MEM_DESC_POOL_IF_NAMED  (1u << 8)

// how a policy is written: enum dj_pool_policy's order
static const char* const dj_internal_mem_desc_policy_names[] =
{
    "monotonic", "free_list", "generational"
};

/**
 * @brief The released slots waiting for reuse.
 *
 * @param[in] _pool  the pool.
 * @return the slots; 0 where the build keeps no free list.
 */
static
dj_pool_index
d_internal_mem_desc_pool_free(
    const struct dj_pool* _pool
)
{
#if (D_INTERNAL_POOL_FREE_LIST == 1)
    return _pool->free_count;
#else
    (void)_pool;

    return 0u;
#endif
}

/**
 * @brief A pool's plan: its state at the line, its policy and ceiling at the
 *        sentence, and reuse, blocks and where they come from at the detail.
 *
 * @param[in] _object  the pool described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_mem_desc_pool_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_pool* pool = (const struct dj_pool*)_object;
    uint32_t              bits = 0u;

    // at the line: empty, or full
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (pool->live == 0u) ? D_MEM_DESC_POOL_IF_EMPTY : 0u;
        bits |= ( (pool->max_slots != 0u) &&
                  (pool->live >= pool->max_slots) )
                    ? D_MEM_DESC_POOL_IF_FULL : 0u;
    }

    // at the sentence: its policy
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (pool->policy == (uint8_t)D_POOL_POLICY_MONOTONIC)
                    ? D_MEM_DESC_POOL_IF_MONOTONIC : 0u;
        bits |= (pool->policy == (uint8_t)D_POOL_POLICY_FREE_LIST)
                    ? D_MEM_DESC_POOL_IF_FREE_LIST : 0u;
        bits |= (pool->policy == (uint8_t)D_POOL_POLICY_GENERATIONAL)
                    ? D_MEM_DESC_POOL_IF_GENERATIONAL : 0u;
        bits |= (pool->max_slots != 0u) ? D_MEM_DESC_POOL_IF_BOUNDED : 0u;
    }

    // in detail: reuse, blocks, and a name
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (d_internal_mem_desc_pool_free(pool) != 0u)
                    ? D_MEM_DESC_POOL_IF_REUSE : 0u;
        bits |= (pool->block_count != 0u) ? D_MEM_DESC_POOL_IF_BLOCKS : 0u;
        bits |= (d_internal_mem_desc_source_name(&pool->source) != NULL)
                    ? D_MEM_DESC_POOL_IF_NAMED : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a pool's fields; a policy past the enum's is none.
 *
 * @param[in] _object  the pool described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_mem_desc_pool_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_pool* pool = (const struct dj_pool*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_MEM_DESC_POOL_LIVE:
            return d_internal_mem_desc_index(pool->live);
        case D_MEM_DESC_POOL_CAPACITY:
            return d_internal_mem_desc_index(pool->capacity);
        case D_MEM_DESC_POOL_SLOT_SIZE:
            return d_internal_mem_desc_size(pool->payload);
        case D_MEM_DESC_POOL_POLICY:
            return (pool->policy < 3u)
                       ? d_ostream_value_text(
                             dj_internal_mem_desc_policy_names[pool->policy])
                       : d_ostream_value_none();
        case D_MEM_DESC_POOL_MAX:
            return d_internal_mem_desc_index(pool->max_slots);
        case D_MEM_DESC_POOL_FREE:
            return d_internal_mem_desc_index(
                       d_internal_mem_desc_pool_free(pool));
        case D_MEM_DESC_POOL_BLOCKS:
            return d_internal_mem_desc_size(pool->block_count);
        case D_MEM_DESC_POOL_PER_BLOCK:
            return d_internal_mem_desc_index(pool->slots_per_block);
        case D_MEM_DESC_POOL_STRIDE:
            return d_internal_mem_desc_size(pool->stride);
        case D_MEM_DESC_POOL_ALIGN:
            return d_internal_mem_desc_size(pool->align);
        case D_MEM_DESC_POOL_SOURCE:
            return d_ostream_value_text(
                       d_internal_mem_desc_source_name(&pool->source));
        default:
            return d_ostream_value_none();
    }
}

#if (D_INTERNAL_MEM_STATS == 1)
/**
 * @brief A pool's contents: its tally, one level down.
 *
 * @param[in]     _object  the pool described.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_mem_desc_pool_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    return d_internal_mem_desc_stats_contents(
               &((const struct dj_pool*)_object)->stats,
               _sink);
}

    // D_MEM_DESC_POOL_CONTENTS
    //   constant: a pool's contents describer, its tally one level down; NULL
    // without the tallies.
    #define D_MEM_DESC_POOL_CONTENTS  d_internal_mem_desc_pool_contents
#else
    // D_MEM_DESC_POOL_CONTENTS
    //   constant: NULL: without the tallies, a pool's contents are not
    // described.
    #define D_MEM_DESC_POOL_CONTENTS  NULL
#endif  // D_INTERNAL_MEM_STATS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_full[] =
    { D_DESC_T("full"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_pool_live[] =
    { D_DESC_F(D_MEM_DESC_POOL_LIVE), D_DESC_T(" of "),
      D_DESC_F(D_MEM_DESC_POOL_CAPACITY), D_DESC_T(" slot"), D_DESC_PL,
      D_DESC_T(" in use"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_mem_desc_ops_monotonic[] =
    { D_DESC_T("monotonic"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_free_list[] =
    { D_DESC_T("free-list"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_generational[] =
    { D_DESC_T("generational"), D_DESC_END };
static const struct dj_desc_op dj_internal_mem_desc_ops_pool_max[] =
    { D_DESC_T("It may hold at most "), D_DESC_F(D_MEM_DESC_POOL_MAX),
      D_DESC_T(" slot"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
static const struct dj_desc_op dj_internal_mem_desc_ops_pool_of[] =
    { D_DESC_T("of "), D_DESC_F(D_MEM_DESC_POOL_SLOT_SIZE),
      D_DESC_T("-byte slots"), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, STATE)
static const struct dj_desc_op dj_internal_mem_desc_ops_pool_reuse[] =
    { D_DESC_T("It has "), D_DESC_F(D_MEM_DESC_POOL_FREE),
      D_DESC_T(" slot"), D_DESC_PL, D_DESC_T(" to reuse."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_mem_desc_ops_pool_blocks[] =
    { D_DESC_T("Its slots are "), D_DESC_F(D_MEM_DESC_POOL_STRIDE),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_T(" apart, in "),
      D_DESC_F(D_MEM_DESC_POOL_BLOCKS), D_DESC_T(" block"), D_DESC_PL,
      D_DESC_T(" of "), D_DESC_F(D_MEM_DESC_POOL_PER_BLOCK), D_DESC_T("."),
      D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, PROVENANCE)
static const struct dj_desc_op dj_internal_mem_desc_ops_pool_source[] =
    { D_DESC_T("Its blocks come from "), D_DESC_F(D_MEM_DESC_POOL_SOURCE),
      D_DESC_T("."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_mem_desc_ops_pool[] =
    { D_DESC_T("pool"), D_DESC_END };

static const struct dj_desc_unit dj_internal_mem_desc_pool_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_MEM_DESC_POOL_IF_EMPTY,
                0u,
                dj_internal_mem_desc_ops_empty),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_MEM_DESC_POOL_IF_FULL,
                0u,
                dj_internal_mem_desc_ops_full),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_QUALITY,
                D_MEM_DESC_POOL_IF_MONOTONIC,
                0u,
                dj_internal_mem_desc_ops_monotonic),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_QUALITY,
                D_MEM_DESC_POOL_IF_FREE_LIST,
                0u,
                dj_internal_mem_desc_ops_free_list),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_QUALITY,
                D_MEM_DESC_POOL_IF_GENERATIONAL,
                0u,
                dj_internal_mem_desc_ops_generational),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_mem_desc_ops_pool),
#if D_DESC_BUILT(SENTENCE, TYPE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_COMPLEMENT,
                0u,
                0u,
                dj_internal_mem_desc_ops_pool_of),
#endif
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_MEM_DESC_POOL_IF_EMPTY,
                dj_internal_mem_desc_ops_pool_live),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_POOL_IF_BOUNDED,
                0u,
                dj_internal_mem_desc_ops_pool_max),
#endif
#if D_DESC_BUILT(DETAILED, STATE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_POOL_IF_REUSE,
                0u,
                dj_internal_mem_desc_ops_pool_reuse),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_POOL_IF_BLOCKS,
                0u,
                dj_internal_mem_desc_ops_pool_blocks),
#endif
#if D_DESC_BUILT(DETAILED, PROVENANCE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_MEM_DESC_POOL_IF_NAMED,
                0u,
                dj_internal_mem_desc_ops_pool_source),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_mem_desc_pool_fields[] =
{
    D_DESC_FIELD("live",
                 "slots in use",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("capacity",
                 "slots",
                 D_DESC_LAYER_COST,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("slot_size",
                 "bytes a slot",
                 D_DESC_LAYER_TYPE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("policy",
                 "policy",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("max_slots",
                 "at most",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("free_count",
                 "slots to reuse",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("block_count",
                 "blocks",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("slots_per_block",
                 "slots a block",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("stride",
                 "bytes between slots",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("align",
                 "alignment",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("source",
                 "source",
                 D_DESC_LAYER_PROVENANCE,
                 2u,
                 D_DESC_TRUTH_IMPLEMENTATION)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_pool =
{
    "pool",
    "pool",
    D_DESC_UNITS_TABLE(dj_internal_mem_desc_pool_units),
    D_DESC_FIELDS_TABLE(dj_internal_mem_desc_pool_fields),
    d_internal_mem_desc_pool_plan,
    d_internal_mem_desc_pool_read,
    D_MEM_DESC_POOL_CONTENTS
};

#endif  // D_INTERNAL_DESC_OF_MEMORY


//==============================================================================
// 7.  LAYOUT
//==============================================================================

/*
d_desc_of_mem_layout
  Memory's layout rows as this library was built: the header's table,
compiled with the library's knobs.
*/
size_t
d_desc_of_mem_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_mem_layout_here(_rows);
}
