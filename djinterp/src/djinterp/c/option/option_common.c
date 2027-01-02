/*******************************************************************************
* djinterp [option]                                              option_common.c
*
*   Implementation of the option cell. See option_common.h for the rationale;
* this file carries only what the code needs to be read correctly.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/option/option_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/option/option_common.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy


//==============================================================================
// 1.  STATUS
//==============================================================================

/*
d_option_ok
  A success carrying its value; the error half is left zero.
*/
struct dj_option_result
d_option_ok(
    uint32_t _value
)
{
    struct dj_option_result result = { 0 };

    result.is_ok         = true;
    result.payload.value = _value;

    return result;
}

/*
d_option_fail
  A failure carrying its status; the value half is left zero.
*/
struct dj_option_result
d_option_fail(
    int32_t _status
)
{
    struct dj_option_result result = { 0 };

    result.is_ok         = false;
    result.payload.error = _status;

    return result;
}

/*
d_option_result_status
  A success reads as OK, so a caller tests one integer whichever half the
result holds; a null result is an invalid argument rather than a crash.
*/
int32_t
d_option_result_status(
    const struct dj_option_result* _result
)
{
    // no result to read
    if (_result == NULL)
    {
        return (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
    }

    return ( _result->is_ok
                 ? (int32_t)D_OPTION_STATUS_OK
                 : _result->payload.error );
}

/*
d_option_status_name
  A switch over the statuses, with no default, so a status added to the enum
without a name here draws a compiler warning; a value outside the enum reads as
UNKNOWN.
*/
const char*
d_option_status_name(
    enum dj_option_status _status
)
{
    switch (_status)
    {
        case D_OPTION_STATUS_OK:                  return "OK";
        case D_OPTION_STATUS_KEY_ABSENT:          return "KEY_ABSENT";
        case D_OPTION_STATUS_KEY_DUPLICATE:       return "KEY_DUPLICATE";
        case D_OPTION_STATUS_VALUE_TYPE_MISMATCH: return "VALUE_TYPE_MISMATCH";
        case D_OPTION_STATUS_KEY_TYPE_MISMATCH:   return "KEY_TYPE_MISMATCH";
        case D_OPTION_STATUS_NO_VALUE:            return "NO_VALUE";
        case D_OPTION_STATUS_POLICY_REJECTED:     return "POLICY_REJECTED";
        case D_OPTION_STATUS_CONFLICT:            return "CONFLICT";
        case D_OPTION_STATUS_INVALID_ARGUMENT:    return "INVALID_ARGUMENT";
        case D_OPTION_STATUS_BUFFER_TOO_SMALL:    return "BUFFER_TOO_SMALL";
        case D_OPTION_STATUS_CAPACITY:            return "CAPACITY";
        case D_OPTION_STATUS_VALUE_CAPACITY:      return "VALUE_CAPACITY";
        case D_OPTION_STATUS_NO_MEMORY:           return "NO_MEMORY";
    }

    return "UNKNOWN";
}

/*
d_option_status_message
  A switch over the statuses, as d_option_status_name's: a status added without
a message draws a warning, and a value outside the enum reads as an unknown
status.
*/
const char*
d_option_status_message(
    enum dj_option_status _status
)
{
    switch (_status)
    {
        case D_OPTION_STATUS_OK:
            return "the operation completed";
        case D_OPTION_STATUS_KEY_ABSENT:
            return "no option in the set carries that key";
        case D_OPTION_STATUS_KEY_DUPLICATE:
            return "the key is already present; a set's keys are unique";
        case D_OPTION_STATUS_VALUE_TYPE_MISMATCH:
            return "the value's width does not match the slot's";
        case D_OPTION_STATUS_KEY_TYPE_MISMATCH:
            return "the key's declared type does not match the set's";
        case D_OPTION_STATUS_NO_VALUE:
            return "the option is unary and carries no value";
        case D_OPTION_STATUS_POLICY_REJECTED:
            return "the merge policy refused this position";
        case D_OPTION_STATUS_CONFLICT:
            return "the sets conflict; their plain union is not defined";
        case D_OPTION_STATUS_INVALID_ARGUMENT:
            return "an argument was null, aliased, or out of range";
        case D_OPTION_STATUS_BUFFER_TOO_SMALL:
            return "the destination is too small; the required size is "
                   "reported";
        case D_OPTION_STATUS_CAPACITY:
            return "the schema array is full";
        case D_OPTION_STATUS_VALUE_CAPACITY:
            return "the value block is full";
        case D_OPTION_STATUS_NO_MEMORY:
            return "an allocation failed";
    }

    return "unknown status";
}


//==============================================================================
// 2.  THE CELL
//==============================================================================

/*
d_option_make
  Flags outside D_OPTION_FLAG_MASK are dropped, so a cell is never made with
reserved bits set and d_option_is_valid can treat them as corruption.
*/
struct dj_option
d_option_make(
    uint64_t       _key,
    dj_type_info16 _key_type,
    dj_type_info16 _value_type,
    uint32_t       _value_offset,
    uint32_t       _value_size,
    uint32_t       _flags
)
{
    struct dj_option option = { 0 };

    option.key          = _key;
    option.value_offset = _value_offset;
    option.value_size   = _value_size;
    option.key_type     = _key_type;
    option.value_type   = _value_type;
    option.flags        = (_flags & D_OPTION_FLAG_MASK);

    return option;
}

/*
d_option_make_unary
  A unary cell is d_option_make's with no value type, no offset, no size and
the UNARY flag: one way to build a cell, whichever kind.
*/
struct dj_option
d_option_make_unary(
    uint64_t       _key,
    dj_type_info16 _key_type
)
{
    return d_option_make(_key,
                         _key_type,
                         (dj_type_info16)0,
                         0u,
                         0u,
                         D_OPTION_FLAG_UNARY);
}

/*
d_option_is_valid
  Reserved flag bits must be clear, and the width must agree with the kind:
none for a unary cell, some for a valued one.
*/
bool
d_option_is_valid(
    const struct dj_option* _option
)
{
    // no option is not valid
    if (_option == NULL)
    {
        return false;
    }

    //   reserved bits must be zero, so an old cell is distinguishable from a
    // corrupt one.
    if ((_option->flags & ~D_OPTION_FLAG_MASK) != 0u)
    {
        return false;
    }

    //   a unary option occupies no bytes; a valued one occupies some.
    if ((_option->flags & D_OPTION_FLAG_UNARY) != 0u)
    {
        return (_option->value_size == 0u);
    }

    return (_option->value_size > 0u);
}

/*
d_option_is_unary
  The UNARY flag; a null cell is not unary.
*/
bool
d_option_is_unary(
    const struct dj_option* _option
)
{
    return ( (_option != NULL) &&
             ((_option->flags & D_OPTION_FLAG_UNARY) != 0u) );
}

/*
d_option_is_assigned
  The ASSIGNED flag, set by d_option_write; a null cell is not assigned.
*/
bool
d_option_is_assigned(
    const struct dj_option* _option
)
{
    return ( (_option != NULL) &&
             ((_option->flags & D_OPTION_FLAG_ASSIGNED) != 0u) );
}

/*
d_option_has_interned_key
  The INTERNED_KEY flag; a null cell has none.
*/
bool
d_option_has_interned_key(
    const struct dj_option* _option
)
{
    return ( (_option != NULL) &&
             ((_option->flags & D_OPTION_FLAG_INTERNED_KEY) != 0u) );
}

/*
d_option_value_size
  The cell's width; a null cell is zero wide.
*/
uint32_t
d_option_value_size(
    const struct dj_option* _option
)
{
    return ( (_option != NULL) ? _option->value_size : 0u );
}


//==============================================================================
// 3.  ORDERING - KEY ONLY
//==============================================================================

/*
d_option_key_less
  Keys are compared, not subtracted: the difference of two 64-bit keys
overflows an int. A null side compares equal, so a sort never faults on one.
*/
int
d_option_key_less(
    const void* _lhs,
    const void* _rhs,
    void*       _context
)
{
    (void)_context;

    const struct dj_option* lhs = (const struct dj_option*)_lhs;
    const struct dj_option* rhs = (const struct dj_option*)_rhs;

    // no key sorts before another
    if ( (lhs == NULL) ||
         (rhs == NULL) )
    {
        return 0;
    }

    //   subtraction would overflow on 64-bit keys, so compare rather than
    // arithmetic.
    if (lhs->key < rhs->key)
    {
        return -1;
    }

    return ( (lhs->key > rhs->key) ? 1 : 0 );
}

/*
d_option_key_eq
  Identity by key alone; a null side is never equal.
*/
bool
d_option_key_eq(
    const struct dj_option* _lhs,
    const struct dj_option* _rhs
)
{
    // no key equals another
    if ( (_lhs == NULL) ||
         (_rhs == NULL) )
    {
        return false;
    }

    return (_lhs->key == _rhs->key);
}


//==============================================================================
// 4.  THE CARRIER AND THE PROJECTION
//==============================================================================

/*
d_option_project_value
  pi = id: a carrier over the cell's own bytes. A unary cell, or a valued one
with no block, projects to the absent carrier, since there is no value to have
either way.
*/
struct dj_option_carrier
d_option_project_value(
    const struct dj_option* _option,
    const unsigned char*    _values,
    void*                   _context
)
{
    struct dj_option_carrier carrier = { 0 };

    (void)_context;

    carrier.data      = NULL;
    carrier.size      = 0u;
    carrier.has_value = 0u;

    //   a unary option projects to the absent carrier; so does a valued one
    // whose block is missing, since there is no value of the requested kind
    // to be had either way.
    if ( (_option == NULL)                               ||
         (_values == NULL)                               ||
         ((_option->flags & D_OPTION_FLAG_UNARY) != 0u)  ||
         (_option->value_size == 0u) )
    {
        return carrier;
    }

    carrier.data      = (const void*)(_values + _option->value_offset);
    carrier.size      = _option->value_size;
    carrier.has_value = 1u;

    return carrier;
}

/*
d_option_carrier_eq
  The .tex's structural rule: absent equals absent, absent differs from
present, and two present carriers compare. Widths must agree before anything
else, since comparing a common prefix would call two differently typed slots
equal; then the comparator decides, or the bytes do.
*/
bool
d_option_carrier_eq(
    const struct dj_option_carrier* _lhs,
    const struct dj_option_carrier* _rhs,
    fn_binary_predicate             _compare,
    void*                           _context
)
{
    // no carrier equals another
    if ( (_lhs == NULL) ||
         (_rhs == NULL) )
    {
        return false;
    }

    //   the .tex's structural rule, in three lines: absent equals absent,
    // absent differs from present, present compares.
    if ( (_lhs->has_value == 0u) ||
         (_rhs->has_value == 0u) )
    {
        return (_lhs->has_value == _rhs->has_value);
    }

    //   a width disagreement is a value disagreement. Comparing the common
    // prefix would report two differently-typed slots as equal.
    if (_lhs->size != _rhs->size)
    {
        return false;
    }

    // a comparator, where given, decides
    if (_compare != NULL)
    {
        return _compare(_lhs->data,
                        _rhs->data,
                        _context);
    }

    return (memcmp(_lhs->data,
                   _rhs->data,
                   (size_t)_lhs->size) == 0);
}


//==============================================================================
// 5.  IDENTITY - KEY AND VALUE
//==============================================================================

/*
d_option_value_eq
  Each side is projected, null selecting pi = id as option_common.h's section 5
documents, and the carriers compared.
*/
bool
d_option_value_eq(
    const struct dj_option* _lhs,
    const unsigned char*    _lhs_values,
    const struct dj_option* _rhs,
    const unsigned char*    _rhs_values,
    fn_option_project       _project,
    fn_binary_predicate     _compare,
    void*                   _context
)
{
    //   NULL selects pi = id, which is a documented default rather than a
    // silent one - see option_common.h section 5.
    const fn_option_project project = (_project != NULL)
                                          ? _project
                                          : &d_option_project_value;

    struct dj_option_carrier lhs_carrier = project(_lhs,
                                                   _lhs_values,
                                                   _context);
    struct dj_option_carrier rhs_carrier = project(_rhs,
                                                   _rhs_values,
                                                   _context);

    return d_option_carrier_eq(&lhs_carrier,
                               &rhs_carrier,
                               _compare,
                               _context);
}

/*
d_option_eq
  Identity is key and value: the keys first, as the cheaper test, then the
values under the projection.
*/
bool
d_option_eq(
    const struct dj_option* _lhs,
    const unsigned char*    _lhs_values,
    const struct dj_option* _rhs,
    const unsigned char*    _rhs_values,
    fn_option_project       _project,
    fn_binary_predicate     _compare,
    void*                   _context
)
{
    // options with different keys differ
    if (!d_option_key_eq(_lhs,
                         _rhs))
    {
        return false;
    }

    return d_option_value_eq(_lhs,
                             _lhs_values,
                             _rhs,
                             _rhs_values,
                             _project,
                             _compare,
                             _context);
}


//==============================================================================
// 6.  SLOT ACCESS
//==============================================================================

/*
d_option_slot
  The value's address in the block, by offset; null for a unary cell, a missing
block or a null cell.
*/
void*
d_option_slot(
    const struct dj_option* _option,
    unsigned char*          _values
)
{
    // no option, no values, or no value size: no slot
    if ( (_option == NULL)  ||
         (_values == NULL)  ||
         (_option->value_size == 0u) )
    {
        return NULL;
    }

    return (void*)(_values + _option->value_offset);
}

/*
d_option_slot_const
  d_option_slot's address, read-only.
*/
const void*
d_option_slot_const(
    const struct dj_option* _option,
    const unsigned char*    _values
)
{
    // no option, no values, or no value size: no slot
    if ( (_option == NULL)  ||
         (_values == NULL)  ||
         (_option->value_size == 0u) )
    {
        return NULL;
    }

    return (const void*)(_values + _option->value_offset);
}

/*
d_option_read
  The width is checked rather than trusted: a short read would return a
truncated value under a success status.
*/
struct dj_option_result
d_option_read(
    const struct dj_option* _option,
    const unsigned char*    _values,
    void*                   _out,
    size_t                  _out_size
)
{
    // the option and the output are both needed
    if ( (_option == NULL) ||
         (_out == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a unary option has no value to read
    if ((_option->flags & D_OPTION_FLAG_UNARY) != 0u)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_NO_VALUE);
    }

    //   the width is checked rather than trusted: a short read would return
    // a truncated value under a success status.
    if ((size_t)_option->value_size != _out_size)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH);
    }

    const void* slot = d_option_slot_const(_option,
                                           _values);

    if (slot == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_NO_VALUE);
    }

    memcpy(_out,
           slot,
           _out_size);

    return d_option_ok((uint32_t)_out_size);
}

/*
d_option_write
  The width is checked as d_option_read's is, and a write marks the cell
ASSIGNED, so a set can tell a value given from a default left.
*/
struct dj_option_result
d_option_write(
    struct dj_option* _option,
    unsigned char*    _values,
    const void*       _value,
    size_t            _value_size
)
{
    // the option and the value are both needed
    if ( (_option == NULL) ||
         (_value == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a unary option has no value to write
    if ((_option->flags & D_OPTION_FLAG_UNARY) != 0u)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_NO_VALUE);
    }

    // the value must be the slot's size
    if ((size_t)_option->value_size != _value_size)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH);
    }

    void* slot = d_option_slot(_option,
                               _values);

    if (slot == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_NO_VALUE);
    }

    memcpy(slot,
           _value,
           _value_size);

    _option->flags |= D_OPTION_FLAG_ASSIGNED;

    return d_option_ok((uint32_t)_value_size);
}
