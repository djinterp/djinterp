/*******************************************************************************
* djinterp [c][desc]                                                desc_units.h
*
*   desc's light default: units of fill-in-the-blank text, chosen when a type
* is compiled and by a plan read from the object's values at run time, then
* written once, front to back. Nothing written is ever rewritten, and nothing
* allocates.
*
*   A TYPE IS AUTHORED ONCE. A type gives desc a field list - each value's
* key, label, layer, importance and truth - one reader for those fields, a
* plan, and units that name the fields. Prose comes from the units
* (d_desc_units_say); facts come from the field list (d_desc_facts), through
* desc.h's sink to any machine. Both read the same reader, so they cannot
* disagree, and a field nobody asked for is never read.
*
*   A DESCRIPTION IS CONCENTRIC. A ring says how much is said, each including
* the ones inside it: a name, a line, a sentence, the detail. A layer says
* what a unit is about (desc.h's layers), and a reader hides the layers it
* does not want; the noun, which names the type, is always written. A unit
* goes in a slot, and the slots are in the order a person says the parts:
* the adjectives by kind, the noun, what completes it, what the object has,
* then remarks, each a sentence.
*
* HOW TO USE
* ----------
*   A type is authored as a field list (D_DESC_FIELD), units (D_DESC_UNIT, of
* ops: D_DESC_T, D_DESC_F, D_DESC_PL, D_DESC_WORDS, D_DESC_END), a plan and a
* reader, gathered in a dj_desc_type named dj_desc_type_<name> (D_DESC_OF).
* d_desc_units_say writes its prose to a put (d_desc_put_buffer fills a
* caller's buffer); d_desc_facts and d_desc_run_facts give its facts to a
* sink.
*
* OPTIONS
* -------
*   desc's djin, "desc", lets a run choose among what the knobs built:
* desc.ring, desc.layers, and desc.<type>.ring for a type declared to desc
* (d_desc_declare; desc_options.h).
*
* CONFIGURATION
* -------------
*   Knobs fix what a build has (cfg_desc.h): D_CFG_DESC_UNITS, D_CFG_DESC_FACTS,
* D_CFG_DESC_RING_MAX, D_CFG_DESC_LAYERS_BUILT and their defaults.
*
*
* path:      /inc/djinterp/c/desc/desc_units.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RINGS, SLOTS AND ARTICLES
    -------------------------
    1.  Rings
    2.  What is built
    3.  Slots
    4.  Articles
2.  A TYPE'S TABLES
    ---------------
    1.  Ops
    2.  An op array's entries
    3.  Units
    4.  A unit table's rows
    5.  Fields
    6.  A field list's rows
    7.  The plan
    8.  The reader
    9.  The type
    10. Naming and tables
3.  DESCRIBING
    ----------
    1.  Flags
    2.  Saying
    3.  Buffers
    4.  Filling a buffer
    5.  Facts
4.  OPTIONS
    -------
    1.  Declaring a type
    2.  Rings and layers
*/

#ifndef DJINTERP_C_DESC_UNITS_H
#define DJINTERP_C_DESC_UNITS_H 1

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcpy
// djinterp
#include "./desc.h"                                // facts, sinks, puts
#include "../../config/c/desc/cfg_desc.h"          // D_CFG_DESC_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RINGS, SLOTS AND ARTICLES
//==============================================================================

// 1.1    Rings
//------------------------------------------------------------------------------
//   how much is said. Each ring includes the ones inside it.

// D_DESC_RING_NAME
//   constant: "file tree".
#define D_DESC_RING_NAME      0u

// D_DESC_RING_LINE
//   constant: "a file tree with 6 nodes".
#define D_DESC_RING_LINE      1u

// D_DESC_RING_SENTENCE
//   constant: its policies, and a sentence more.
#define D_DESC_RING_SENTENCE  2u

// D_DESC_RING_DETAILED
//   constant: what costs a walk to know.
#define D_DESC_RING_DETAILED  3u

// D_DESC_RING_COUNT
//   constant: how many rings there are.
#define D_DESC_RING_COUNT     4u

// D_DESC_RING_OPTION
//   constant: d_desc_units_say: what desc.ring says.
#define D_DESC_RING_OPTION    0xFEu

// D_DESC_RING_NEVER
//   constant: a unit no ring shows.
#define D_DESC_RING_NEVER     0xFFu

// 1.2    What is built
//------------------------------------------------------------------------------
// D_DESC_BUILT
//   macro: whether this build has the units of a ring and a layer, each named
// without its prefix - D_DESC_BUILT(LINE, STATE) - for #if around a unit
// table's row. desc.h's layers are enum constants, which #if cannot read, so
// the names map to numbers here; a misspelt name is an undefined macro, which
// -Wundef reports.
#define D_DESC_BUILT(ring, layer)                                              \
    D_INTERNAL_DESC_BUILT(D_INTERNAL_DESC_RING_##ring,                         \
                          D_INTERNAL_DESC_LAYER_##layer)

// D_INTERNAL_DESC_BUILT
//   macro: D_DESC_BUILT, on the numbers its names map to.
#define D_INTERNAL_DESC_BUILT(ring, layer)                                     \
    ( (D_CFG_DESC_ENABLED != 0) && (D_CFG_DESC_UNITS != 0)        &&           \
      ((ring) <= D_CFG_DESC_RING_MAX)                             &&           \
      ((((D_CFG_DESC_LAYERS_BUILT) >> (layer)) & 1) != 0) )

// D_INTERNAL_DESC_RING_NAME
//   constant: D_DESC_RING_NAME, for #if.
#define D_INTERNAL_DESC_RING_NAME         0

// D_INTERNAL_DESC_RING_LINE
//   constant: D_DESC_RING_LINE, for #if.
#define D_INTERNAL_DESC_RING_LINE         1

// D_INTERNAL_DESC_RING_SENTENCE
//   constant: D_DESC_RING_SENTENCE, for #if.
#define D_INTERNAL_DESC_RING_SENTENCE     2

// D_INTERNAL_DESC_RING_DETAILED
//   constant: D_DESC_RING_DETAILED, for #if.
#define D_INTERNAL_DESC_RING_DETAILED     3

// D_INTERNAL_DESC_LAYER_IDENTITY
//   constant: D_DESC_LAYER_IDENTITY, for #if.
#define D_INTERNAL_DESC_LAYER_IDENTITY    0

// D_INTERNAL_DESC_LAYER_TYPE
//   constant: D_DESC_LAYER_TYPE, for #if.
#define D_INTERNAL_DESC_LAYER_TYPE        1

// D_INTERNAL_DESC_LAYER_STATE
//   constant: D_DESC_LAYER_STATE, for #if.
#define D_INTERNAL_DESC_LAYER_STATE       2

// D_INTERNAL_DESC_LAYER_INTENT
//   constant: D_DESC_LAYER_INTENT, for #if.
#define D_INTERNAL_DESC_LAYER_INTENT      3

// D_INTERNAL_DESC_LAYER_POLICY
//   constant: D_DESC_LAYER_POLICY, for #if.
#define D_INTERNAL_DESC_LAYER_POLICY      4

// D_INTERNAL_DESC_LAYER_HEALTH
//   constant: D_DESC_LAYER_HEALTH, for #if.
#define D_INTERNAL_DESC_LAYER_HEALTH      5

// D_INTERNAL_DESC_LAYER_PROVENANCE
//   constant: D_DESC_LAYER_PROVENANCE, for #if.
#define D_INTERNAL_DESC_LAYER_PROVENANCE  6

// D_INTERNAL_DESC_LAYER_CONTENTS
//   constant: D_DESC_LAYER_CONTENTS, for #if.
#define D_INTERNAL_DESC_LAYER_CONTENTS    7

// D_INTERNAL_DESC_LAYER_COST
//   constant: D_DESC_LAYER_COST, for #if.
#define D_INTERNAL_DESC_LAYER_COST        8

// 1.3    Slots
//------------------------------------------------------------------------------
//   where a unit goes, in the order a person says the parts. Adjectives of one
// kind take commas between them; of different kinds, a space.

// D_DESC_SLOT_NONE
//   constant: nowhere: a row whose slot it is never shows.
#define D_DESC_SLOT_NONE        0u

// D_DESC_SLOT_CONDITION
//   constant: how it is now: "empty", "full".
#define D_DESC_SLOT_CONDITION   1u

// D_DESC_SLOT_SIZE
//   constant: "fixed-size".
#define D_DESC_SLOT_SIZE        2u

// D_DESC_SLOT_QUALITY
//   constant: "immutable".
#define D_DESC_SLOT_QUALITY     3u

// D_DESC_SLOT_SHAPE
//   constant: "ordered".
#define D_DESC_SLOT_SHAPE       4u

// D_DESC_SLOT_ORIGIN
//   constant: "Windows-style".
#define D_DESC_SLOT_ORIGIN      5u

// D_DESC_SLOT_NOUN
//   constant: "file tree": always written.
#define D_DESC_SLOT_NOUN        6u

// D_DESC_SLOT_COMPLEMENT
//   constant: "mapping uint32_t to text".
#define D_DESC_SLOT_COMPLEMENT  7u

// D_DESC_SLOT_WITH
//   constant: "with 6 nodes and a custom allocator".
#define D_DESC_SLOT_WITH        8u

// D_DESC_SLOT_REMARK
//   constant: "Its root is src.".
#define D_DESC_SLOT_REMARK      9u

// 1.4    Articles
//------------------------------------------------------------------------------
//   a unit's own article, when its first letter or number would choose wrongly
// ("a unique", "an hour").

// D_DESC_ARTICLE_AUTO
//   constant: chosen by the unit's first letter or number.
#define D_DESC_ARTICLE_AUTO   0u

// D_DESC_ARTICLE_A
//   constant: "a".
#define D_DESC_ARTICLE_A      1u

// D_DESC_ARTICLE_AN
//   constant: "an".
#define D_DESC_ARTICLE_AN     2u


//==============================================================================
// 2.  A TYPE'S TABLES
//==============================================================================

// 2.1    Ops
//------------------------------------------------------------------------------
//   the kinds of step a unit's text is made of.

// D_DESC_OP_END
//   constant: the end of an op array.
#define D_DESC_OP_END         0u

// D_DESC_OP_TEXT
//   constant: a literal.
#define D_DESC_OP_TEXT        1u

// D_DESC_OP_FIELD
//   constant: a field's value, from the reader.
#define D_DESC_OP_FIELD       2u

// D_DESC_OP_PLURAL
//   constant: "s", unless the last number was 1.
#define D_DESC_OP_PLURAL      3u

// D_DESC_OP_WORDS
//   constant: the first text after a 1, else the 2nd.
#define D_DESC_OP_WORDS       4u

// dj_desc_op
//   struct: one step of a unit's text, as the compiler lays it out. A frame's
// blanks are fields, read by their index in the type's field list; a
// misspelt field name does not compile.
struct dj_desc_op
{
    uint8_t     kind;   // D_DESC_OP_*
    uint8_t     field;  // D_DESC_OP_FIELD: its index, 0 to 255
    const char* text;   // TEXT, and WORDS's singular
    const char* other;  // WORDS's plural
};

// 2.2    An op array's entries
//------------------------------------------------------------------------------
//   an array ends with D_DESC_END, and units that say the same thing share
// one.

// D_DESC_T
//   macro: a literal: D_DESC_T("a file tree with ").
#define D_DESC_T(text_)                                                        \
    { (uint8_t)D_DESC_OP_TEXT, 0u, (text_), NULL }

// D_DESC_F
//   macro: a field's value, by its index in the field list.
#define D_DESC_F(field_)                                                       \
    { (uint8_t)D_DESC_OP_FIELD, (uint8_t)(field_), NULL, NULL }

// D_DESC_PL
//   macro: "s", unless the last number was 1.
#define D_DESC_PL                                                              \
    { (uint8_t)D_DESC_OP_PLURAL, 0u, NULL, NULL }

// D_DESC_WORDS
//   macro: one text after a 1, the other after any other number:
// D_DESC_WORDS("child", "children").
#define D_DESC_WORDS(one_, many_)                                              \
    { (uint8_t)D_DESC_OP_WORDS, 0u, (one_), (many_) }

// D_DESC_END
//   macro: the end of an op array.
#define D_DESC_END                                                             \
    { (uint8_t)D_DESC_OP_END, 0u, NULL, NULL }

// 2.3    Units
//------------------------------------------------------------------------------
// dj_desc_unit
//   struct: one unit: where it goes, when it shows, and its text. It shows when
// its ring is in force, its layer is wanted (the noun's always is), and the
// plan has every bit of `on` and none of `off`. 24 bytes on x86-64.
struct dj_desc_unit
{
    const struct dj_desc_op* ops;      // shared; ends with D_DESC_END
    uint32_t                 on;       // plan bits it needs
    uint32_t                 off;      // plan bits it must not have
    uint8_t                  ring;     // D_DESC_RING_*
    uint8_t                  layer;    // enum dj_desc_layer
    uint8_t                  slot;     // D_DESC_SLOT_*
    uint8_t                  article;  // D_DESC_ARTICLE_*
};

// 2.4    A unit table's rows
//------------------------------------------------------------------------------
// D_DESC_UNIT
//   macro: a unit table's row, its article chosen by its first word.
#define D_DESC_UNIT(ring, layer, slot, on, off, ops)                           \
    D_DESC_UNIT_ARTICLE(ring, layer, slot, on, off, ops, D_DESC_ARTICLE_AUTO)

// D_DESC_UNIT_ARTICLE
//   macro: a unit table's row, its article given: D_DESC_ARTICLE_*.
#define D_DESC_UNIT_ARTICLE(ring, layer, slot, on, off, ops, article)          \
    { (ops), (uint32_t)(on), (uint32_t)(off), (uint8_t)(ring),                 \
      (uint8_t)(layer), (uint8_t)(slot), (uint8_t)(article) }

// 2.5    Fields
//------------------------------------------------------------------------------
// dj_desc_field
//   struct: one field: what a fact of it carries besides its value. Its index
// in the list is what a unit's D_DESC_F names and the reader reads.
struct dj_desc_field
{
    const char* key;         // the fact's key: "node_count"
    const char* label;       // prose's: "nodes"; may be null
    uint8_t     layer;       // enum dj_desc_layer
    uint8_t     importance;  // 0 the headline .. 3 the detail
    uint8_t     truth;       // enum dj_desc_truth
    uint8_t     reserved;    // 0
};

// 2.6    A field list's rows
//------------------------------------------------------------------------------
// D_DESC_FIELD
//   macro: a field list's row.
#define D_DESC_FIELD(key, label, layer, importance, truth)                     \
    { (key), (label), (uint8_t)(layer), (uint8_t)(importance),                 \
      (uint8_t)(truth), 0u }

// 2.7    The plan
//------------------------------------------------------------------------------
// fn_desc_plan
//   function pointer: the plan. It reads the values that choose units and
// grammar, for the ring in force, before anything is written, and returns bits
// the units' `on` and `off` test.
typedef uint32_t (*fn_desc_plan)(const void* _object,
                                 uint32_t    _ring);

// 2.8    The reader
//------------------------------------------------------------------------------
// fn_desc_read
//   function pointer: reads one field, by its index, when a unit being written
// or a fact being emitted reaches it, and only then.
typedef struct dj_ostream_value (*fn_desc_read)(const void* _object,
                                                uint32_t    _field);

// 2.9    The type
//------------------------------------------------------------------------------
// dj_desc_type
//   struct: what desc knows of a type. Usually a const object beside the type's
// own unit, named dj_desc_type_<name> for D_DESC_OF.
struct dj_desc_type
{
    const char*                 name;         // an identifier: the scope of
                                              // its options, desc.<name>.ring
    const char*                 noun;         // its name in prose: the "type"
                                              // fact's value
    const struct dj_desc_unit*  units;        // null when none are built
    size_t                      unit_count;   // how many units
    const struct dj_desc_field* fields;       // null when facts are not built
    size_t                      field_count;  // how many fields
    fn_desc_plan                plan;         // may be null: no bits
    fn_desc_read                read;         // may be null: no fields
    fn_desc_describer           contents;     // nested contents, written by
                                              // hand; may be null
};

// 2.10   Naming and tables
//------------------------------------------------------------------------------
// D_DESC_OF
//   macro: a described type's dj_desc_type: dj_desc_type_<name>'s address.
#define D_DESC_OF(name) (&dj_desc_type_##name)

// D_DESC_UNITS_TABLE
//   macro: a unit table's pointer and count for a dj_desc_type's
// initialiser, or null and 0 when the knobs leave units out, so the table may
// sit inside #if D_CFG_DESC_UNITS.
#if D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS
    #define D_DESC_UNITS_TABLE(table)                                          \
        (table), (sizeof(table) / sizeof((table)[0]))
#else
    #define D_DESC_UNITS_TABLE(table)  NULL, 0u
#endif

// D_DESC_FIELDS_TABLE
//   macro: a field list's pointer and count, as D_DESC_UNITS_TABLE, or null
// and 0 when the knobs leave facts out.
#if D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS
    #define D_DESC_FIELDS_TABLE(table)                                         \
        (table), (sizeof(table) / sizeof((table)[0]))
#else
    #define D_DESC_FIELDS_TABLE(table)  NULL, 0u
#endif


//==============================================================================
// 3.  DESCRIBING
//==============================================================================

// 3.1    Flags
//------------------------------------------------------------------------------
// D_DESC_CAPITAL
//   constant: d_desc_units_say's flag to begin with a capital letter.
#define D_DESC_CAPITAL        1u

// D_DESC_LAYERS_OPTION
//   constant: d_desc_units_say's layers argument to take desc.layers.
#define D_DESC_LAYERS_OPTION  0xFFFFFFFFu

// 3.2    Saying
//------------------------------------------------------------------------------
/**
 * @brief Describes an object in prose: decides from its values, then writes
 *        once, front to back, in a sentence's order.
 *
 * @param[in] _type     the type's description.
 * @param[in] _object   the object.
 * @param[in] _ring     D_DESC_RING_*; D_DESC_RING_OPTION for desc.ring, or
 *                      desc.<type>.ring when the type was declared. A ring
 *                      past D_CFG_DESC_RING_MAX is the last one built.
 * @param[in] _layers   the layers wanted, bits of enum dj_desc_layer; or
 *                      D_DESC_LAYERS_OPTION for desc.layers. Layers not built
 *                      are never shown.
 * @param[in] _flags    D_DESC_CAPITAL, or 0.
 * @param[in] _put      where the text goes; it is only ever appended to.
 * @param[in] _context  the put's.
 * @return 0 once written; 1 when the put asked to stop; -1 for a null type,
 *         object or put, or a build without units.
 */
int
d_desc_units_say(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _ring,
    uint32_t                   _layers,
    uint32_t                   _flags,
    fn_desc_put                _put,
    void*                      _context
);

// 3.3    Buffers
//------------------------------------------------------------------------------
// dj_desc_buffer
//   struct: a caller's buffer as a put's context: text goes in as far as it
// fits, always followed by a NUL, and `truncated` says whether all of it did.
struct dj_desc_buffer
{
    char*    data;       // the caller's storage
    size_t   capacity;   // bytes, the NUL's included
    size_t   size;       // bytes written, the NUL's excluded
    uint32_t truncated;  // 1 once text did not fit
};

// 3.4    Filling a buffer
//------------------------------------------------------------------------------
/**
 * @brief Makes a buffer empty, over the caller's storage.
 *
 * @param[out] _buffer    the buffer.
 * @param[in]  _data      the storage; may be null when _capacity is 0.
 * @param[in]  _capacity  its size.
 */
D_INLINE void
d_desc_buffer_init(
    struct dj_desc_buffer* _buffer,
    char*                  _data,
    size_t                 _capacity
)
{
    _buffer->data      = _data;
    _buffer->capacity  = _capacity;
    _buffer->size      = 0u;
    _buffer->truncated = 0u;

    if (_capacity != 0u)
    {
        _data[0] = '\0';
    }

    return;
}

/**
 * @brief A put into a struct dj_desc_buffer, its context.
 *
 * @param[in,out] _context  the buffer.
 * @param[in]     _text     the text's bytes.
 * @param[in]     _size     how many bytes.
 * @return 0 when the text fit; 1 when it did not, so the writer stops.
 */
D_INLINE int
d_desc_put_buffer(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_desc_buffer* buffer = (struct dj_desc_buffer*)_context;
    size_t                 room   = 0u;

    if (buffer->capacity > buffer->size + 1u)
    {
        room = buffer->capacity - buffer->size - 1u;
    }

    if (_size > room)
    {
        _size             = room;
        buffer->truncated = 1u;
    }

    if (_size != 0u)
    {
        memcpy(buffer->data + buffer->size, _text, _size);
        buffer->size += _size;
    }

    if (buffer->capacity != 0u)
    {
        buffer->data[buffer->size] = '\0';
    }

    return (buffer->truncated != 0u) ? 1 : 0;
}

// 3.5    Facts
//------------------------------------------------------------------------------
/**
 * @brief The facts a type's field list derives, into a sink: first "type",
 *        the type's noun, then each field the sink wants, read only then,
 *        then the type's nested contents, if it describes them.
 *
 * @note A fact describer for one type: to give it a fn_desc_describer, wrap
 *       it in a function that names the type.
 *
 * @param[in]     _type    the type's description.
 * @param[in]     _object  the object.
 * @param[in,out] _sink    the sink.
 * @return 0 to go on; 1 once the sink has stopped; -1 for a null argument,
 *         or a build without facts.
 */
int
d_desc_facts(
    const struct dj_desc_type* _type,
    const void*                _object,
    struct dj_desc_sink*       _sink
);

/**
 * @brief Describes an object's facts to the sink's machine: its begin, the
 *        facts, then its end, as d_desc_run.
 *
 * @param[in,out] _sink    the sink.
 * @param[in]     _type    the type's description.
 * @param[in]     _object  the object.
 * @return as d_desc_facts.
 */
int
d_desc_run_facts(
    struct dj_desc_sink*       _sink,
    const struct dj_desc_type* _type,
    const void*                _object
);


//==============================================================================
// 4.  OPTIONS
//==============================================================================

// 4.1    Declaring a type
//------------------------------------------------------------------------------
/**
 * @brief Declares a type to desc, so desc.<name>.ring may be set for it: its
 *        name becomes a scope of desc's djin. Declare a type before reading
 *        the settings that name it.
 *
 * @param[in] _type  the type; its name must be an identifier.
 * @return 0 when declared, already declared, or options are not built; -1
 *         for a null type or name, or when D_CFG_DESC_SCOPES are taken.
 */
int
d_desc_declare(
    const struct dj_desc_type* _type
);

// 4.2    Rings and layers
//------------------------------------------------------------------------------
/**
 * @brief The ring a type is described at when nobody says: desc.<name>.ring
 *        when the type was declared and it is set, else desc.ring, else
 *        D_CFG_DESC_RING.
 *
 * @param[in] _type  the type, or null for desc.ring alone.
 * @return D_DESC_RING_*.
 */
uint32_t
d_desc_option_ring(
    const struct dj_desc_type* _type
);

/**
 * @brief The layers a description shows when nobody says: desc.layers, else
 *        D_CFG_DESC_LAYERS.
 *
 * @return bits of enum dj_desc_layer.
 */
uint32_t
d_desc_option_layers(void);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_UNITS_H
