/*******************************************************************************
* djinterp [option]                                          option_set_common.c
*
*   Implementation of the flat option set and the relation algebra of
* body-options.tex. See option_set_common.h for the rationale.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/option/option_set_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../inc/djinterp/c/option/option_set_common.h"  // corresponding header

// std
#include <string.h>  // memset, memmove


//==============================================================================
// 1.  CONSTRUCTION
//==============================================================================

/*
d_option_set_view
  A view, not a copy: the set addresses the caller's two blocks and starts
empty, so nothing is allocated and nothing is freed.
*/
struct dj_option_set
d_option_set_view(
    struct dj_option* _options,
    unsigned char*    _values,
    uint32_t          _capacity,
    uint32_t          _value_capacity
)
{
    struct dj_option_set set = { 0 };

    set.options        = _options;
    set.values         = _values;
    set.count          = 0u;
    set.capacity       = _capacity;
    set.value_used     = 0u;
    set.value_capacity = _value_capacity;

    return set;
}

/*
d_option_set_clear
  Emptying resets the two counts; the blocks keep their bytes, which no cell
addresses any longer.
*/
void
d_option_set_clear(
    struct dj_option_set* _set
)
{
    // no set to clear
    if (_set == NULL)
    {
        return;
    }

    _set->count      = 0u;
    _set->value_used = 0u;

    return;
}

/*
d_option_set_is_valid
  The invariants checked rather than trusted: counts within capacity, every
slot inside the block it claims, keys unique - multiplicity 1, the run-time
counterpart of the C++ face's value_pack_unique - and one key type across the
set.
*/
bool
d_option_set_is_valid(
    const struct dj_option_set* _set
)
{
    // no set is not valid
    if (_set == NULL)
    {
        return false;
    }

    // counts past their capacities are not valid
    if ( (_set->count > _set->capacity) ||
         (_set->value_used > _set->value_capacity) )
    {
        return false;
    }

    // options counted must be there
    if ( (_set->count > 0u) &&
         (_set->options == NULL) )
    {
        return false;
    }

    // each option valid, within the values, and its key not repeated
    for (uint32_t i = 0u; i < _set->count; ++i)
    {
        const struct dj_option* option = &_set->options[i];

        if (!d_option_is_valid(option))
        {
            return false;
        }

        //   the slot must lie inside the block it claims to address.
        if (option->value_size > 0u)
        {
            // a value past the values used is not valid
            if (((uint64_t)option->value_offset +
                 (uint64_t)option->value_size) > (uint64_t)_set->value_used)
            {
                return false;
            }
        }

        //   MULTIPLICITY 1, checked rather than assumed. This is the set's
        // central invariant and the run-time counterpart of the C++ face's
        // value_pack_unique static_assert.
        for (uint32_t j = (i + 1u); j < _set->count; ++j)
        {
            if (_set->options[j].key == option->key)
            {
                return false;
            }
        }

        //   one key type across the set - the counterpart of all_same_type.
        if (_set->options[0].key_type != option->key_type)
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 2.  POPULATION
//==============================================================================

/*
d_option_set_add
  The offset is assigned here, from the running high-water mark under the
slot's own alignment. A caller never computes one, which is the only way the
offsets-not-pointers decision survives editing.
*/
struct dj_option_result
d_option_set_add(
    struct dj_option_set* _set,
    uint64_t              _key,
    dj_type_info16        _key_type,
    dj_type_info16        _value_type,
    uint32_t              _value_size,
    uint32_t              _value_align
)
{
    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a key already held is refused
    if (d_option_set_contains(_set,
                              _key))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    }

    // every key in a set has one type
    if ( (_set->count > 0u) &&
         (_set->options[0].key_type != _key_type) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_TYPE_MISMATCH);
    }

    // no room for another option
    if (_set->count >= _set->capacity)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_CAPACITY);
    }

    //   the offset is assigned HERE, from the running high-water mark, under
    // the slot's own alignment. A caller never computes one, which is the only
    // way the offsets-not-pointers decision survives editing.
    uint32_t align = ((_value_align == 0u) ? 1u : _value_align);
    uint32_t offset = (((_set->value_used + align) - 1u) / align) * align;

    // no room for its value
    if (((uint64_t)offset + (uint64_t)_value_size) >
        (uint64_t)_set->value_capacity)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_VALUE_CAPACITY);
    }

    uint32_t index = _set->count;

    _set->options[index] = d_option_make(_key,
                                         _key_type,
                                         _value_type,
                                         offset,
                                         _value_size,
                                         D_OPTION_FLAG_NONE);

    // the value starts zeroed
    if (_value_size > 0u)
    {
        memset(_set->values + offset,
               0,
               (size_t)_value_size);
    }

    _set->value_used = (offset + _value_size);
    _set->count      = (index + 1u);

    return d_option_ok(index);
}

/*
d_option_set_add_unary
  A unary cell takes no bytes, so only the cell's room and the key's uniqueness
are checked.
*/
struct dj_option_result
d_option_set_add_unary(
    struct dj_option_set* _set,
    uint64_t              _key,
    dj_type_info16        _key_type
)
{
    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a key already held is refused
    if (d_option_set_contains(_set,
                              _key))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    }

    // every key in a set has one type
    if ( (_set->count > 0u) &&
         (_set->options[0].key_type != _key_type) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_TYPE_MISMATCH);
    }

    // no room for another option
    if (_set->count >= _set->capacity)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_CAPACITY);
    }

    uint32_t index = _set->count;
    _set->options[index] = d_option_make_unary(_key,
                                               _key_type);
    _set->count          = (index + 1u);

    return d_option_ok(index);
}

/*
d_option_set_add_cell
  A lowered cell carries no alignment, so the slot's own width stands in for
it, capped at eight: exact for every scalar, conservative for the rest. An
over-aligned type passes its alignment through d_option_set_add instead.
*/
struct dj_option_result
d_option_set_add_cell(
    struct dj_option_set*   _set,
    const struct dj_option* _option,
    const void*             _value
)
{
    // a set and an option are both needed
    if ( (_set == NULL) ||
         (_option == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a unary option takes no value
    if ((_option->flags & D_OPTION_FLAG_UNARY) != 0u)
    {
        return d_option_set_add_unary(_set,
                                      _option->key,
                                      _option->key_type);
    }

    //   the lowered cell carries no alignment, so the slot's own width is used
    // as its alignment requirement, capped at eight. That is conservative and
    // exact for every scalar; an over-aligned type would need the alignment
    // passed, which is what d_option_set_add is for.
    uint32_t align = _option->value_size;

    // no alignment past eight bytes
    if (align > 8u)
    {
        align = 8u;
    }

    struct dj_option_result result = d_option_set_add(_set,
                                                      _option->key,
                                                      _option->key_type,
                                                      _option->value_type,
                                                      _option->value_size,
                                                      align);

    if (!result.is_ok)
    {
        return result;
    }

    //   a value given is copied in; the result stays the new cell's index, as
    // it is without a value, and not the width the write reports.
    if (_value != NULL)
    {
        struct dj_option*       placed  = &_set->options[result.payload.value];
        struct dj_option_result written = d_option_write(
                                              placed,
                                              _set->values,
                                              _value,
                                              (size_t)_option->value_size);

        if (!written.is_ok)
        {
            return written;
        }
    }

    return result;
}

/*
d_option_set_remove
  By key: find, then remove by index. An absent key is the formal failure find
already reports.
*/
struct dj_option_result
d_option_set_remove(
    struct dj_option_set* _set,
    uint64_t              _key
)
{
    uint32_t index = 0u;

    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // an absent key is the formal failure find already reports
    if (!d_option_set_find(_set,
                           _key,
                           &index))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);
    }

    return d_option_set_remove_at(_set,
                                  index);
}

/*
d_option_set_remove_at
  The cells after it move one place down, keeping declaration order. The
removed cell's bytes stay in the block until d_option_set_compact reclaims
them.
*/
struct dj_option_result
d_option_set_remove_at(
    struct dj_option_set* _set,
    uint32_t              _index
)
{
    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // an index past the count names nothing
    if (_index >= _set->count)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);
    }

    // the cells after it, one place down
    if (_index + 1u < _set->count)
    {
        memmove(&_set->options[_index],
                &_set->options[_index + 1u],
                sizeof(struct dj_option) *
                    (size_t)(_set->count - _index - 1u));
    }

    --_set->count;

    return d_option_ok(_index);
}


//==============================================================================
// 3.  QUERIES
//==============================================================================

/*
d_option_set_size
  The cell count; a null set is empty.
*/
uint32_t
d_option_set_size(
    const struct dj_option_set* _set
)
{
    return ((_set != NULL) ? _set->count : 0u);
}

/*
d_option_set_empty
  Whether the size is zero.
*/
bool
d_option_set_empty(
    const struct dj_option_set* _set
)
{
    return (d_option_set_size(_set) == 0u);
}

/*
d_option_set_find
  A linear scan, since the set is flat and unordered. The index is left
untouched on a miss, so a miss cannot be mistaken for index 0.
*/
bool
d_option_set_find(
    const struct dj_option_set* _set,
    uint64_t                    _key,
    uint32_t*                   _out_index
)
{
    // no set, or no options, holds nothing
    if ( (_set == NULL) ||
         (_set->options == NULL) )
    {
        return false;
    }

    // the option with the key
    for (uint32_t i = 0u; i < _set->count; ++i)
    {
        if (_set->options[i].key == _key)
        {
            //   _out_index is left untouched on a miss, so a miss cannot be
            // mistaken for index 0.
            if (_out_index != NULL)
            {
                *_out_index = i;
            }

            return true;
        }
    }

    return false;
}

/*
d_option_set_contains
  d_option_set_find without the index.
*/
bool
d_option_set_contains(
    const struct dj_option_set* _set,
    uint64_t                    _key
)
{
    return d_option_set_find(_set,
                             _key,
                             NULL);
}

/*
d_option_set_at
  Bounds-checked: null past the end rather than a cell that is not there.
*/
struct dj_option*
d_option_set_at(
    struct dj_option_set* _set,
    uint32_t              _index
)
{
    // no set, or an index past the count, names nothing
    if ( (_set == NULL) ||
         (_index >= _set->count) )
    {
        return NULL;
    }

    return &_set->options[_index];
}

/*
d_option_set_at_const
  d_option_set_at, read-only.
*/
const struct dj_option*
d_option_set_at_const(
    const struct dj_option_set* _set,
    uint32_t                    _index
)
{
    // no set, or an index past the count, names nothing
    if ( (_set == NULL) ||
         (_index >= _set->count) )
    {
        return NULL;
    }

    return &_set->options[_index];
}

/*
d_option_set_key_at
  The key of the cell at an index; false past the end or for a null out.
*/
bool
d_option_set_key_at(
    const struct dj_option_set* _set,
    uint32_t                    _index,
    uint64_t*                   _out_key
)
{
    const struct dj_option* option = d_option_set_at_const(_set,
                                                           _index);

    // no option there, or nowhere to put its key
    if ( (option == NULL) ||
         (_out_key == NULL) )
    {
        return false;
    }

    *_out_key = option->key;

    return true;
}

/*
d_option_set_key_type
  The first cell's key type, which d_option_set_is_valid holds every cell to; 0
for an empty set.
*/
dj_type_info16
d_option_set_key_type(
    const struct dj_option_set* _set
)
{
    // an empty set has no key type
    if ( (_set == NULL) ||
         (_set->count == 0u) )
    {
        return (dj_type_info16)0;
    }

    return _set->options[0].key_type;
}


//==============================================================================
// 4.  ACCESS
//==============================================================================

/*
d_option_set_get
  Find the key, then read the cell, so the width check is the cell's own.
*/
struct dj_option_result
d_option_set_get(
    const struct dj_option_set* _set,
    uint64_t                    _key,
    void*                       _out,
    size_t                      _out_size
)
{
    uint32_t index = 0u;

    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    if (!d_option_set_find(_set,
                           _key,
                           &index))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);
    }

    return d_option_read(&_set->options[index],
                         _set->values,
                         _out,
                         _out_size);
}

/*
d_option_set_set
  Find the key, then write the cell, which marks it assigned.
*/
struct dj_option_result
d_option_set_set(
    struct dj_option_set* _set,
    uint64_t              _key,
    const void*           _value,
    size_t                _value_size
)
{
    uint32_t index = 0u;

    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    if (!d_option_set_find(_set,
                           _key,
                           &index))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);
    }

    return d_option_write(&_set->options[index],
                          _set->values,
                          _value,
                          _value_size);
}

/*
d_option_set_is_assigned
  Whether the key's cell was written; false for an absent key.
*/
bool
d_option_set_is_assigned(
    const struct dj_option_set* _set,
    uint64_t                    _key
)
{
    uint32_t index = 0u;

    if (!d_option_set_find(_set,
                           _key,
                           &index))
    {
        return false;
    }

    return d_option_is_assigned(&_set->options[index]);
}


//==============================================================================
// 5.  THE RELATION ALGEBRA
//==============================================================================
//
//   Four relations, and the quantifier is what distinguishes them. Each is
// written to make its own quantifier visible rather than sharing a helper that
// would hide it.

/*
d_option_set_key_equal
  Equal counts plus one-way containment give equal key sets, because keys are
unique by invariant.
*/
bool
d_option_set_key_equal(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs
)
{
    // both sets are needed
    if ( (_lhs == NULL) ||
         (_rhs == NULL) )
    {
        return false;
    }

    //   equal cardinality plus one-way containment gives set equality, because
    // keys are unique by invariant.
    if (_lhs->count != _rhs->count)
    {
        return false;
    }

    // every key of one in the other
    for (uint32_t i = 0u; i < _lhs->count; ++i)
    {
        if (!d_option_set_contains(_rhs,
                                   _lhs->options[i].key))
        {
            return false;
        }
    }

    return true;
}

/*
d_option_set_agrees
  Agreement quantifies over the overlap only: a key in one set alone is not
consulted, which is why disjoint sets agree vacuously and why the relation is
not transitive.
*/
bool
d_option_set_agrees(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
)
{
    uint32_t j = 0u;

    // both sets are needed
    if ( (_lhs == NULL) ||
         (_rhs == NULL) )
    {
        return false;
    }

    //   agreement quantifies over the overlap only. Keys present in just one
    // set are not consulted at all, which is why disjoint sets agree
    // vacuously - and why this relation is NOT transitive.
    for (uint32_t i = 0u; i < _lhs->count; ++i)
    {
        if (!d_option_set_find(_rhs,
                               _lhs->options[i].key,
                               &j))
        {
            continue;
        }

        if (!d_option_eq(&_lhs->options[i],
                         _lhs->values,
                         &_rhs->options[j],
                         _rhs->values,
                         _project,
                         _compare,
                         _context))
        {
            return false;
        }
    }

    return true;
}

/*
d_option_set_conflicts
  The first shared key whose options differ is written out as the witness, so a
caller can act on the diagnosis rather than only receive it.
*/
bool
d_option_set_conflicts(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context,
    uint64_t*                   _out_key
)
{
    uint32_t j = 0u;

    // both sets are needed
    if ( (_lhs == NULL) ||
         (_rhs == NULL) )
    {
        return false;
    }

    // each key both sets hold, by value
    for (uint32_t i = 0u; i < _lhs->count; ++i)
    {
        if (!d_option_set_find(_rhs,
                               _lhs->options[i].key,
                               &j))
        {
            continue;
        }

        if (!d_option_eq(&_lhs->options[i],
                         _lhs->values,
                         &_rhs->options[j],
                         _rhs->values,
                         _project,
                         _compare,
                         _context))
        {
            //   the witness, so a caller can act on the diagnosis rather than
            // only receive it.
            if (_out_key != NULL)
            {
                *_out_key = _lhs->options[i].key;
            }

            return true;
        }
    }

    return false;
}

/*
d_option_set_equal
  Equality quantifies over the union: equal key sets, then agreement, since on
equal key sets identical on the overlap and identical everywhere coincide - the
.tex's own decomposition.
*/
bool
d_option_set_equal(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
)
{
    //   equality quantifies over the union: same key set, then identical
    // options at every key. Given equal key sets, "identical on the overlap"
    // and "identical everywhere" coincide, so agreement finishes the job -
    // which is the .tex's own decomposition, not a shortcut.
    if (!d_option_set_key_equal(_lhs,
                                _rhs))
    {
        return false;
    }

    return d_option_set_agrees(_lhs,
                               _rhs,
                               _project,
                               _compare,
                               _context);
}


//==============================================================================
// 6.  UNION AND INTERSECTION
//==============================================================================

/*
d_option_set_key_intersection
  The two-call protocol: measure when _out is null, then call again with room
for that many. A buffer too short still takes the keys it has room for.
*/
struct dj_option_result
d_option_set_key_intersection(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    uint64_t*                   _out,
    uint32_t                    _capacity
)
{
    // both sets are needed
    if ( (_lhs == NULL) ||
         (_rhs == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    uint32_t n = 0u;

    // each key both sets hold
    for (uint32_t i = 0u; i < _lhs->count; ++i)
    {
        if (!d_option_set_contains(_rhs,
                                   _lhs->options[i].key))
        {
            continue;
        }

        //   the two-call protocol: measure when _out is NULL; a buffer too
        // short still takes the keys it has room for.
        if ( (_out != NULL) &&
             (n < _capacity) )
        {
            _out[n] = _lhs->options[i].key;
        }

        ++n;
    }

    // the keys must fit where they go
    if ( (_out != NULL) &&
         (n > _capacity) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL);
    }

    return d_option_ok(n);
}

/*
d_option_set_intersection
  Identity-filtered, not key-filtered: a shared key carrying different options
belongs to neither set's intersection. The output must be a third set, since
cells are copied while both inputs are read.
*/
struct dj_option_result
d_option_set_intersection(
    struct dj_option_set*       _out,
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
)
{
    uint32_t j = 0u;

    // the output and both sets are needed
    if ( (_out == NULL)  ||
         (_lhs == NULL)  ||
         (_rhs == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // the output may not be an input
    if ( (_out == _lhs) ||
         (_out == _rhs) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    d_option_set_clear(_out);

    // each key both sets hold, with the left's value
    for (uint32_t i = 0u; i < _lhs->count; ++i)
    {
        if (!d_option_set_find(_rhs,
                               _lhs->options[i].key,
                               &j))
        {
            continue;
        }

        //   IDENTITY-FILTERED, not key-filtered: a shared key carrying
        // different options belongs to neither set's intersection.
        if (!d_option_eq(&_lhs->options[i],
                         _lhs->values,
                         &_rhs->options[j],
                         _rhs->values,
                         _project,
                         _compare,
                         _context))
        {
            continue;
        }

        struct dj_option_result added =
            d_option_set_add_cell(_out,
                                  &_lhs->options[i],
                                  d_option_slot_const(
                                      &_lhs->options[i],
                                      _lhs->values));

        if (!added.is_ok)
        {
            return added;
        }
    }

    return d_option_ok(_out->count);
}

/*
d_option_set_union
  The union is partial: body-options.tex defines it only for agreeing sets. A
conflicting union does not exist, so the failure is formal - a mechanical
status would tell the caller to retry with more room, which cannot help.
*/
struct dj_option_result
d_option_set_union(
    struct dj_option_set*       _out,
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
)
{
    // the output and both sets are needed
    if ( (_out == NULL)  ||
         (_lhs == NULL)  ||
         (_rhs == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // the output may not be an input
    if ( (_out == _lhs) ||
         (_out == _rhs) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    //   the union is partial. body-options.tex: valid "if, and only if,
    // O1 ~ O2". A conflicting union does not exist, so this is FORMAL - no
    // amount of extra buffer would make it exist, and a mechanical status
    // would tell the caller to retry.
    if (!d_option_set_agrees(_lhs,
                             _rhs,
                             _project,
                             _compare,
                             _context))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_CONFLICT);
    }

    d_option_set_clear(_out);

    // every option of the left
    for (uint32_t i = 0u; i < _lhs->count; ++i)
    {
        struct dj_option_result added =
            d_option_set_add_cell(_out,
                                  &_lhs->options[i],
                                  d_option_slot_const(&_lhs->options[i],
                                                      _lhs->values));

        if (!added.is_ok)
        {
            return added;
        }
    }

    // then each of the right's the left lacks
    for (uint32_t i = 0u; i < _rhs->count; ++i)
    {
        //   shared keys are already present, and the sets agree, so either
        // copy would do. Skipping keeps the left set's order.
        if (d_option_set_contains(_lhs,
                                  _rhs->options[i].key))
        {
            continue;
        }

        struct dj_option_result added =
            d_option_set_add_cell(_out,
                                  &_rhs->options[i],
                                  d_option_slot_const(
                                      &_rhs->options[i],
                                      _rhs->values));

        if (!added.is_ok)
        {
            return added;
        }
    }

    return d_option_ok(_out->count);
}


//==============================================================================
// 7.  TRAVERSAL
//==============================================================================

/*
d_option_set_for_each
  A stopped walk reports how far it got, which gives quantifiers and early-exit
searches the same shape as a full traversal.
*/
uint32_t
d_option_set_for_each(
    const struct dj_option_set* _set,
    fn_option_visit             _visit,
    void*                       _context
)
{
    // a set and a visitor are both needed
    if ( (_set == NULL) ||
         (_visit == NULL) )
    {
        return 0u;
    }

    // visit each option until the visitor stops
    for (uint32_t i = 0u; i < _set->count; ++i)
    {
        if (!_visit(&_set->options[i],
                    _set->values,
                    i,
                    _context))
        {
            //   a stopped walk reports how far it got, which is what gives
            // quantifiers and early-exit searches the same shape as a full
            // traversal.
            return (i + 1u);
        }
    }

    return _set->count;
}

/*
d_option_set_fold
  Each cell through the step, in order; a step that returns false stops the
fold, which then reports false.
*/
bool
d_option_set_fold(
    const struct dj_option_set* _set,
    void*                       _accumulator,
    fn_accumulator              _step,
    void*                       _context
)
{
    // a set and a step are both needed
    if ( (_set == NULL) ||
         (_step == NULL) )
    {
        return false;
    }

    // fold each option until a step fails
    for (uint32_t i = 0u; i < _set->count; ++i)
    {
        if (!_step(_accumulator,
                   &_set->options[i],
                   _context))
        {
            return false;
        }
    }

    return true;
}

/*
d_option_set_is_canon
  Canonical means ascending by key; one pass over adjacent pairs.
*/
bool
d_option_set_is_canon(
    const struct dj_option_set* _set
)
{
    // no set is not canonical
    if (_set == NULL)
    {
        return false;
    }

    // canonical means keys in ascending order
    for (uint32_t i = 1u; i < _set->count; ++i)
    {
        if (_set->options[i - 1u].key > _set->options[i].key)
        {
            return false;
        }
    }

    return true;
}

/*
d_option_set_canon
  An insertion sort of the cells; the value block is not touched. Each cell
carries its own offset, so reordering moves no value byte - the payoff of
offsets over pointers, and what makes canonicalising allocation-free.
*/
struct dj_option_result
d_option_set_canon(
    struct dj_option_set* _set
)
{
    uint32_t j = 0u;

    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    //   cells are permuted; the value block is not touched.
    //   Each cell carries its own offset, so reordering the schema does not
    // move a single byte of value. That is the payoff of offsets over
    // pointers, and it is what makes canonicalisation allocation-free: an
    // in-place repack would need either scratch space or a cycle-following
    // permutation with an unbounded temporary, and neither is available on a
    // fixed-storage tier.
    //   Insertion sort: the arrays are small, it is stable, and stability
    // matters because it makes canon idempotent on an already-sorted set.
    for (uint32_t i = 1u; i < _set->count; ++i)
    {
        struct dj_option pivot = _set->options[i];

        j = i;

        // insertion sort: shift larger keys right
        while ( (j > 0u) &&
                (_set->options[j - 1u].key > pivot.key) )
        {
            _set->options[j] = _set->options[j - 1u];
            --j;
        }

        _set->options[j] = pivot;
    }

    return d_option_ok(_set->count);
}

/*
d_option_set_byte_size
  Arithmetic, not a traversal: the cells' size plus the bytes in use, goal 4's
run-time sizeof for a flat set.
*/
size_t
d_option_set_byte_size(
    const struct dj_option_set* _set
)
{
    // no set has no size
    if (_set == NULL)
    {
        return 0u;
    }

    //   arithmetic, not a traversal - goal 4's runtime sizeof for a flat set.
    return ( (sizeof(struct dj_option) * (size_t)_set->count) +
             (size_t)_set->value_used );
}

/**
 * @brief The alignment a slot can be assumed to have, from its offset and its
 *        width.
 *
 * @param[in] _offset  the slot's offset in the block.
 * @param[in] _size    the slot's width.
 * @return the largest power of two, at most eight, that divides both.
 *
 * The lowest set bit of each is the largest power of two dividing it, and the
 * smaller of the two wins; an offset of 0 divides by anything.
 */
static
uint32_t
d_internal_option_set_slot_align(
    uint32_t _offset,
    uint32_t _size
)
{
    uint32_t align = 8u;

    // the lowest set bit of each, the smallest of them winning
    if ( (_offset != 0u) &&
         ((_offset & (~_offset + 1u)) < align) )
    {
        align = _offset & (~_offset + 1u);
    }

    // a size's lowest set bit bounds its alignment
    if ((_size & (~_size + 1u)) < align)
    {
        align = _size & (~_size + 1u);
    }

    return align;
}

/*
d_option_set_compact
  Slots move down in offset order, each to the lowest place its alignment
allows, so no slot ever overwrites one not yet moved; cells keep their order
and only their offsets change.
*/
struct dj_option_result
d_option_set_compact(
    struct dj_option_set* _set
)
{
    // a set is needed
    if (_set == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    const uint32_t before  = _set->value_used;
    uint32_t       mark    = 0u;
    uint32_t       last    = 0u;
    int            started = 0;

    // place the values in offset order, lowest first
    for (;;)
    {
        uint32_t next = _set->count;

        // the slot with the lowest offset not yet moved
        for (uint32_t i = 0u; i < _set->count; ++i)
        {
            const struct dj_option* const cell = &_set->options[i];

            // the next value up from the last placed
            if ( (cell->value_size != 0u)         &&
                 ( (started == 0) ||
                   (cell->value_offset > last) )  &&
                 ( (next == _set->count) ||
                   (cell->value_offset <
                    _set->options[next].value_offset) ) )
            {
                next = i;
            }
        }

        // every value placed
        if (next == _set->count)
        {
            break;
        }

        struct dj_option* const cell  = &_set->options[next];
        const uint32_t          align =
            d_internal_option_set_slot_align(cell->value_offset,
                                             cell->value_size);
        const uint32_t          place = ((mark + align - 1u) / align) * align;

        last    = cell->value_offset;
        started = 1;

        // move the value down when its place changed
        if (place != cell->value_offset)
        {
            memmove(_set->values + place,
                    _set->values + cell->value_offset,
                    (size_t)cell->value_size);
            cell->value_offset = place;
        }

        mark = place + cell->value_size;
    }

    _set->value_used = mark;

    return d_option_ok(before - mark);
}
