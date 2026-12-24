/*******************************************************************************
* djinterp [desc]                                                   desc_units.c
*
*   The units engine, and the facts a field list derives. A description is
* made in two steps: decide, from the object's values, which units show and
* what each slot's separators are; then write, front to back, once. A
* separator is chosen from counts known before the first byte is written, an
* article from the first unit's own text or value, and a capital as its
* letter goes out, so nothing written is ever changed. Numbers are written by
* the stream's writer of values, in the C form under every locale, so prose
* and a machine's output never differ in their digits.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_units.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_units.h"  // corresponding header

// std
#include <ctype.h>   // tolower, toupper
#include <stddef.h>  // NULL, size_t
#include <string.h>  // strchr, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_macro.h"  // D_DESC_MACRO_BUILD
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // fixed streams
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t,
                                                       // uint64_t

#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_MACRO)    &&                                                 \
      (D_CFG_DESC_AT_BUILD) )
    #pragma message(D_DESC_MACRO_BUILD)
#endif

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )

// dj_internal_desc_run
//   struct: one description's state, so each step is a short function.
struct dj_internal_desc_run
{
    const struct dj_desc_type* type;
    const void*                object;
    fn_desc_put                put;
    void*                      context;
    uint32_t                   ring;          // the ring in force
    uint32_t                   layers;        // wanted and built
    uint32_t                   bits;          // the plan
    uint32_t                   capital;       // 1: the next letter is a capital
    uint32_t                   written;       // 1 once anything is written
    uint32_t                   stopped;       // 1 once the put asked to stop
    uint32_t                   last_one;      // 1: the last number was 1
    const struct dj_desc_unit* lead;          // the unit the article is for
    struct dj_ostream_value    lead_value;    // its first field, read once
    uint32_t                   lead_read;     // 1: lead_value holds it
};

/**
 * @brief Appends text to the run's output.
 *
 * @note A capital asked for changes the letter on its way out; no byte already
 *       written is touched.
 *
 * @param[in,out] _run   the run.
 * @param[in]     _text  the text.
 * @param[in]     _size  the text's length in bytes.
 */
static
void
d_internal_desc_put(
    struct dj_internal_desc_run* _run,
    const char*                  _text,
    size_t                       _size
)
{
    char first = 0;

    // nothing to put: the run has stopped, or the text is empty
    if ( (_run->stopped != 0u)  ||
         (_text == NULL)        ||
         (_size == 0u) )
    {
        return;
    }

    // a sentence's first letter goes up to a capital; a first character
    // past ASCII is left whole, since toupper knows bytes, not characters,
    // and a character cut in two reaches a machine as two invalid pieces
    if ( (_run->capital != 0u) &&
         (((unsigned char)_text[0]) < 0x80u) )
    {
        first = (char)toupper((unsigned char)_text[0]);

        // a put that refuses the capital stops the run
        if (_run->put(_run->context,
                      &first,
                      1u) != 0)
        {
            _run->capital = 0u;
            _run->stopped = 1u;

            return;
        }

        ++_text;
        --_size;
    }

    _run->capital = 0u;

    // the rest of the text; a put that refuses it stops the run
    if ( (_size != 0u) &&
         (_run->put(_run->context,
                    _text,
                    _size) != 0) )
    {
        _run->stopped = 1u;
    }

    _run->written = 1u;

    return;
}

/**
 * @brief Whether a unit shows: its slot, its ring, its layer (the noun's
 *        always), and its plan bits.
 *
 * @param[in] _run   the run.
 * @param[in] _unit  the unit.
 * @return 1 when the unit shows; else 0.
 */
static
int
d_internal_desc_active(
    const struct dj_internal_desc_run* _run,
    const struct dj_desc_unit*         _unit
)
{
    // a unit with no slot it may stand in, or above the run's ring, says
    // nothing
    if ( (_unit->slot == D_DESC_SLOT_NONE)   ||
         (_unit->slot > D_DESC_SLOT_REMARK)  ||
         ((uint32_t)_unit->ring > _run->ring) )
    {
        return 0;
    }

    // a unit, the noun aside, says nothing outside the layers the run shows
    if ( (_unit->slot != D_DESC_SLOT_NOUN) &&
         ( (_unit->layer >= (uint8_t)D_DESC_LAYER_COUNT) ||
           (((_run->layers >> _unit->layer) & 1u) == 0u) ) )
    {
        return 0;
    }

    return ( ((_run->bits & _unit->on) == _unit->on) &&
             ((_run->bits & _unit->off) == 0u) ) ? 1 : 0;
}

/**
 * @brief How many units of a slot show: known before the first is written, so
 *        each knows its separator.
 *
 * @param[in] _run   the run.
 * @param[in] _slot  the slot, D_DESC_SLOT_*.
 * @return the units that show.
 */
static
uint32_t
d_internal_desc_count(
    const struct dj_internal_desc_run* _run,
    uint32_t                           _slot
)
{
    uint32_t count = 0u;

    // each unit of the slot that is active counts
    for (size_t index = 0u; index < _run->type->unit_count; ++index)
    {
        if ( (_run->type->units[index].slot == _slot) &&
             (d_internal_desc_active(_run,
                                     &_run->type->units[index]) != 0) )
        {
            ++count;
        }
    }

    return count;
}

/**
 * @brief Reads the field an op names.
 *
 * @note The lead unit's first field is read once, for its article and its text
 *       both.
 *
 * @param[in,out] _run   the run.
 * @param[in]     _unit  the op's unit.
 * @param[in]     _op    the op, a field.
 * @return the field's value; none where the type has no reader.
 */
static
struct dj_ostream_value
d_internal_desc_read(
    struct dj_internal_desc_run* _run,
    const struct dj_desc_unit*   _unit,
    const struct dj_desc_op*     _op
)
{
    // the lead's first field is read once, and kept for its article
    if ( (_unit == _run->lead) &&
         (_op == &_unit->ops[0]) )
    {
        if (_run->lead_read == 0u)
        {
            _run->lead_value = (_run->type->read != NULL)
                                   ? _run->type->read(_run->object,
                                                      _op->field)
                                   : d_ostream_value_none();
            _run->lead_read  = 1u;
        }

        return _run->lead_value;
    }

    return (_run->type->read != NULL)
               ? _run->type->read(_run->object,
                                  _op->field)
               : d_ostream_value_none();
}

/**
 * @brief An integer value's magnitude, as 64 bits.
 *
 * @param[in] _value  the value, an integer.
 * @return the magnitude.
 */
static
uint64_t
d_internal_desc_magnitude(
    const struct dj_ostream_value* _value
)
{
    return ((uint64_t)_value->high << 32) | (uint64_t)_value->low;
}

#if D_CFG_DESC_ARTICLES

/**
 * @brief Whether a number is said with "an": 8, 11, 18, 80, 800, 8000, 11000.
 *
 * @param[in] _number  the number.
 * @return 1 when it is; else 0.
 */
static
int
d_internal_desc_an_number(
    uint64_t _number
)
{
    // only the first group of three digits is heard first: drop the thousands
    while (_number >= 1000u)
    {
        _number /= 1000u;
    }

    // eleven and eighteen begin with a vowel's sound
    if ( (_number == 11u) ||
         (_number == 18u) )
    {
        return 1;
    }

    // otherwise the first digit decides: an eight
    while (_number >= 10u)
    {
        _number /= 10u;
    }

    return (_number == 8u) ? 1 : 0;
}

/**
 * @brief The article before a unit: its own, or the one its first letter or
 *        number takes.
 *
 * @note It reads the unit's first text or value, never what was written.
 *
 * @param[in,out] _run   the run.
 * @param[in]     _unit  the unit.
 * @return "a" or "an", static.
 */
static
const char*
d_internal_desc_article(
    struct dj_internal_desc_run* _run,
    const struct dj_desc_unit*   _unit
)
{
    const struct dj_desc_op* op     = &_unit->ops[0];
    int                      letter = 0;
    struct dj_ostream_value  value = { 0 };

    // an article the unit names is the one it takes
    if (_unit->article != D_DESC_ARTICLE_AUTO)
    {
        return (_unit->article == D_DESC_ARTICLE_AN) ? "an" : "a";
    }

    // a field: its value decides
    if (op->kind == D_DESC_OP_FIELD)
    {
        value = d_internal_desc_read(_run,
                                     _unit,
                                     op);

        // a whole number: by how it is said
        if ( (value.kind == D_OSTREAM_VALUE_INTEGER) &&
             (value.negative == 0) )
        {
            return (d_internal_desc_an_number(
                        d_internal_desc_magnitude(&value)) != 0) ? "an" : "a";
        }

        // a text: by its first letter
        if ( (value.kind == D_OSTREAM_VALUE_TEXT) &&
             (value.size != 0u) )
        {
            letter = (unsigned char)value.text[0];
        }
    }
    else if ( (op->kind == D_DESC_OP_TEXT) &&
              (op->text != NULL) )
    {
        letter = (unsigned char)op->text[0];
    }

    letter = tolower(letter);

    return ( (letter != 0) &&
             (strchr("aeiou",
                     letter) != NULL) ) ? "an"
                                                                   : "a";
}

#endif  // D_CFG_DESC_ARTICLES

/**
 * @brief Finds the unit the article belongs to, from the line ring out: the
 *        first adjective's that shows, else the noun's.
 *
 * @note Known before anything is written.
 *
 * @param[in,out] _run  the run.
 */
static
void
d_internal_desc_find_lead(
    struct dj_internal_desc_run* _run
)
{
    _run->lead = NULL;

    // the lead: the first active unit, slot by slot, from the condition to the
    // noun
    for (uint32_t slot = D_DESC_SLOT_CONDITION;
         ( (_run->lead == NULL) &&
           (slot <= D_DESC_SLOT_NOUN) );
         ++slot)
    {
        for (size_t index = 0u; index < _run->type->unit_count; ++index)
        {
            if ( (_run->type->units[index].slot == slot) &&
                 (d_internal_desc_active(_run,
                                         &_run->type->units[index]) != 0) )
            {
                _run->lead = &_run->type->units[index];

                break;
            }
        }
    }

    return;
}

#if D_CFG_DESC_ARTICLES

/**
 * @brief Writes the article, from the line ring out.
 *
 * @param[in,out] _run  the run.
 */
static
void
d_internal_desc_lead(
    struct dj_internal_desc_run* _run
)
{
    if ( (_run->ring < D_DESC_RING_LINE) ||
         (_run->lead == NULL) )
    {
        return;
    }

    const char* article = d_internal_desc_article(_run,
                                                  _run->lead);
    d_internal_desc_put(_run,
                        article,
                        strlen(article));

    return;
}

#else  // !D_CFG_DESC_ARTICLES

/**
 * @brief Writes nothing: this build has no articles.
 *
 * @param[in,out] _run  the run.
 */
static
void
d_internal_desc_lead(
    struct dj_internal_desc_run* _run
)
{
    (void)_run;

    return;
}

#endif  // D_CFG_DESC_ARTICLES

/**
 * @brief Writes a value's text, and notes whether a number was 1, for the
 *        plural marks after it.
 *
 * @param[in,out] _run    the run.
 * @param[in]     _value  the value.
 */
static
void
d_internal_desc_value(
    struct dj_internal_desc_run*   _run,
    const struct dj_ostream_value* _value
)
{
    char                    buffer[48] = { 0 };
    const char*             text = NULL;
    size_t                  size = 0u;
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    switch (_value->kind)
    {
        case D_OSTREAM_VALUE_TEXT:
            text = _value->text;
            size = _value->size;
            break;
        case D_OSTREAM_VALUE_INTEGER:
        case D_OSTREAM_VALUE_REAL:
            // the stream's digits: one writer for prose and machines alike
            (void)d_ostream_init_fixed(&os,
                                       &fixed,
                                       buffer,
                                       sizeof(buffer),
                                       0);
            (void)d_ostream_write_value(&os,
                                        _value,
                                        NULL);
            (void)d_ostream_close(&os);
            text = buffer;
            size = d_ostream_fixed_length(&fixed);
            _run->last_one =
                (_value->kind == D_OSTREAM_VALUE_INTEGER)
                    ? ( (d_internal_desc_magnitude(_value) == 1u) ? 1u : 0u )
                    : ( ( (_value->real == 1.0) ||
                          (_value->real == -1.0) ) ? 1u : 0u );
            break;
        case D_OSTREAM_VALUE_BOOLEAN:
            text = (_value->low != 0u) ? "true" : "false";
            size = strlen(text);
            break;
        default:
            break;
    }

    d_internal_desc_put(_run,
                        text,
                        size);

    return;
}

/**
 * @brief Writes one unit's ops, in order.
 *
 * @param[in,out] _run   the run.
 * @param[in]     _unit  the unit.
 */
static
void
d_internal_desc_unit(
    struct dj_internal_desc_run* _run,
    const struct dj_desc_unit*   _unit
)
{
    struct dj_ostream_value value = { 0 };

    // each of the unit's ops in turn, until its end or the run stops
    for (const struct dj_desc_op* op = _unit->ops;
         ( (op != NULL)                 &&
           (op->kind != D_DESC_OP_END)  &&
           (_run->stopped == 0u) );
         ++op)
    {
        const char* text = NULL;

        // a text op puts its text as it is
        if (op->kind == D_DESC_OP_TEXT)
        {
            text = op->text;
        }
        // a field's value, written
        else if (op->kind == D_DESC_OP_FIELD)
        {
            value = d_internal_desc_read(_run,
                                         _unit,
                                         op);
            d_internal_desc_value(_run,
                                  &value);
        }
        // an s after any number but one
        else if (op->kind == D_DESC_OP_PLURAL)
        {
            text = (_run->last_one == 0u) ? "s" : NULL;
        }
        // one word for one, another for any other number
        else if (op->kind == D_DESC_OP_WORDS)
        {
            text = (_run->last_one != 0u) ? op->text : op->other;
        }

        // what the op made, put
        if (text != NULL)
        {
            d_internal_desc_put(_run,
                                text,
                                strlen(text));
        }
    }

    return;
}

/**
 * @brief What goes before a slot's unit at its place: the place, the slot's
 *        count and the complements' count decide it, so nothing written
 *        changes later.
 *
 * @param[in] _run          the run.
 * @param[in] _slot         the slot, D_DESC_SLOT_*.
 * @param[in] _place        the unit's place among the slot's units that show.
 * @param[in] _count        the slot's units that show.
 * @param[in] _complements  the complements that show.
 * @return the separator, static; null for none.
 */
static
const char*
d_internal_desc_separator(
    const struct dj_internal_desc_run* _run,
    uint32_t                           _slot,
    uint32_t                           _place,
    uint32_t                           _count,
    uint32_t                           _complements
)
{
    // an adjective: a comma after one of its kind, else a space
    if (_slot < D_DESC_SLOT_NOUN)
    {
        return (_place > 0u) ? ", " : ((_run->written != 0u) ? " " : NULL);
    }

    // the noun follows what came before it with a space
    if (_slot == D_DESC_SLOT_NOUN)
    {
        return (_run->written != 0u) ? " " : NULL;
    }

    // the first complement follows a space, the rest a comma
    if (_slot == D_DESC_SLOT_COMPLEMENT)
    {
        return (_place > 0u) ? ", " : " ";
    }

    // "with" units are listed, the last after "and"
    if (_slot == D_DESC_SLOT_WITH)
    {
        // after the first: a comma, and "and" before the last
        if (_place > 0u)
        {
            return (_place + 1u == _count) ? " and " : ", ";
        }

        return (_complements > 0u) ? ", with " : " with ";
    }

    // a remark: a sentence of its own
    return (_place == 0u) ? ". " : " ";
}

/**
 * @brief Writes a slot's units that show, each after its separator.
 *
 * @param[in,out] _run          the run.
 * @param[in]     _slot         the slot, D_DESC_SLOT_*.
 * @param[in]     _complements  the complements that show.
 */
static
void
d_internal_desc_slot(
    struct dj_internal_desc_run* _run,
    uint32_t                     _slot,
    uint32_t                     _complements
)
{
    uint32_t count = d_internal_desc_count(_run,
                                           _slot);
    uint32_t place = 0u;

    // each active unit of the slot, in the type's order, after its separator
    for (size_t index = 0u;
         ( (index < _run->type->unit_count) &&
           (_run->stopped == 0u) );
         ++index)
    {
        const struct dj_desc_unit* unit = &_run->type->units[index];

        // a unit of another slot, or one not active, is passed over
        if ( (unit->slot != _slot) ||
             (d_internal_desc_active(_run,
                                     unit) == 0) )
        {
            continue;
        }

        const char* separator = d_internal_desc_separator(_run,
                                                          _slot,
                                                          place,
                                                          count,
                                                          _complements);

        if (separator != NULL)
        {
            d_internal_desc_put(_run,
                                separator,
                                strlen(separator));
        }

        d_internal_desc_unit(_run,
                             unit);
        ++place;
    }

    return;
}

/**
 * @brief Sets a run up: what is asked for, as the options and the build allow.
 *
 * @param[in,out] _run     the run.
 * @param[in]     _ring    the ring asked for, or D_DESC_RING_OPTION.
 * @param[in]     _layers  the layers asked for, or D_DESC_LAYERS_OPTION.
 * @param[in]     _flags   the flags, D_DESC_CAPITAL.
 */
static
void
d_internal_desc_begin(
    struct dj_internal_desc_run* _run,
    uint32_t                     _ring,
    uint32_t                     _layers,
    uint32_t                     _flags
)
{
    _run->ring      = (_ring == D_DESC_RING_OPTION)
                          ? d_desc_option_ring(_run->type) : _ring;
    _run->layers    = (_layers == D_DESC_LAYERS_OPTION)
                          ? d_desc_option_layers() : _layers;
    _run->layers   &= (uint32_t)(D_CFG_DESC_LAYERS_BUILT);
    _run->capital   = ((_flags & D_DESC_CAPITAL) != 0u) ? 1u : 0u;
    _run->written   = 0u;
    _run->stopped   = 0u;
    _run->last_one  = 0u;
    _run->lead_read = 0u;

    // the ring is held to the most this build allows
    if (_run->ring > (uint32_t)(D_CFG_DESC_RING_MAX))
    {
        _run->ring = (uint32_t)(D_CFG_DESC_RING_MAX);
    }

    _run->bits = (_run->type->plan != NULL)
                     ? _run->type->plan(_run->object,
                                        _run->ring) : 0u;

    d_internal_desc_find_lead(_run);

    return;
}

/*
d_desc_units_say
  Decides first, from values alone: the ring and the layers, as asked or as the
options say; the units that show; the complements' count; and the unit the
article belongs to. Then writes once, front to back, in a sentence's order: the
article, then each slot from the condition to the remark, until the put stops
it.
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
)
{
    struct dj_internal_desc_run run = { 0 };

    // a type, an object and a put are all needed
    if ( (_type == NULL)    ||
         (_object == NULL)  ||
         (_put == NULL) )
    {
        return -1;
    }

    run.type    = _type;
    run.object  = _object;
    run.put     = _put;
    run.context = _context;

    // 1. decide, from values: nothing is written yet
    d_internal_desc_begin(&run,
                          _ring,
                          _layers,
                          _flags);
    const uint32_t complements = d_internal_desc_count(&run,
                                                       D_DESC_SLOT_COMPLEMENT);

    // 2. write, front to back, once, in a sentence's order
    d_internal_desc_lead(&run);

    // each slot in its order, from the condition to the remarks, until the run
    // stops
    for (uint32_t slot = D_DESC_SLOT_CONDITION;
         ( (slot <= D_DESC_SLOT_REMARK) &&
           (run.stopped == 0u) );
         ++slot)
    {
        d_internal_desc_slot(&run,
                             slot,
                             complements);
    }

    return (run.stopped != 0u) ? 1 : 0;
}

#else  // !(D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS)

/*
d_desc_units_say
  Units are not built: nothing is written, and it says -1.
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
)
{
    (void)_type;
    (void)_object;
    (void)_ring;
    (void)_layers;
    (void)_flags;
    (void)_put;
    (void)_context;

    return -1;
}

#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )

/*
d_desc_facts
  Emits the type's noun as its type fact, then each field the sink wants, read
only then, so a field nobody wants is never read; then the contents describer's
facts, a level down. It stops at the first emit the sink refuses.
*/
int
d_desc_facts(
    const struct dj_desc_type* _type,
    const void*                _object,
    struct dj_desc_sink*       _sink
)
{
    const struct dj_desc_field* field = NULL;

    // a type, an object and a sink are all needed
    if ( (_type == NULL)    ||
         (_object == NULL)  ||
         (_sink == NULL) )
    {
        return -1;
    }

    // the type's noun first; a sink that refuses it ends the facts
    if ( (_type->noun != NULL) &&
         (d_desc_emit(_sink,
                      "type",
                      NULL,
                      d_ostream_value_text(_type->noun),
                      (uint32_t)D_DESC_LAYER_TYPE,
                      0u,
                      (uint32_t)D_DESC_TRUTH_GUARANTEED) != 0) )
    {
        return 1;
    }

    // each field, read and emitted as a fact
    for (size_t index = 0u;
         ( (index < _type->field_count) &&
           (_type->read != NULL) );
         ++index)
    {
        field = &_type->fields[index];

        // a field nobody wants is not read
        if (d_desc_wants(_sink,
                         field->layer,
                         field->importance) == 0)
        {
            if (_sink->stopped != 0u)
            {
                return 1;
            }

            continue;
        }

        if (d_desc_emit(_sink,
                        field->key,
                        field->label,
                        _type->read(_object,
                                    (uint32_t)index),
                        field->layer,
                        field->importance,
                        field->truth) != 0)
        {
            return 1;
        }
    }

    // the contents last, by the type's own describer
    if ( (_type->contents != NULL) &&
         (_type->contents(_object,
                          _sink) != 0) )
    {
        return 1;
    }

    return (_sink->stopped != 0u) ? 1 : 0;
}

#else  // !(D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS)

/*
d_desc_facts
  Says -1: this build has no facts.
*/
int
d_desc_facts(
    const struct dj_desc_type* _type,
    const void*                _object,
    struct dj_desc_sink*       _sink
)
{
    (void)_type;
    (void)_object;
    (void)_sink;

    return -1;
}

#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

/*
d_desc_run_facts
  Brackets d_desc_facts with the machine's begin and end: a begin that refuses
stops the sink before any fact, and the end runs whatever happened. A sink
without a machine has nothing to run.
*/
int
d_desc_run_facts(
    struct dj_desc_sink*       _sink,
    const struct dj_desc_type* _type,
    const void*                _object
)
{
    int result = 0;

    if ( (_sink == NULL)  ||
         (_type == NULL)  ||
         (_object == NULL) )
    {
        return -1;
    }

    // a sink with no machine takes nothing
    if (_sink->machine == NULL)
    {
        return 0;
    }

    // a machine that refuses to begin stops the sink
    if ( (_sink->machine->begin != NULL) &&
         (_sink->machine->begin(_sink->context) != 0) )
    {
        _sink->stopped = 1u;
    }

    if (_sink->stopped == 0u)
    {
        result = d_desc_facts(_type,
                              _object,
                              _sink);
    }

    // the machine ends, whatever came before
    if (_sink->machine->end != NULL)
    {
        _sink->machine->end(_sink->context);
    }

    return (result < 0) ? result : ((_sink->stopped != 0u) ? 1 : 0);
}
