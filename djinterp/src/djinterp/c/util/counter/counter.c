/*******************************************************************************
* djinterp [c][utility]                                                counter.c
*
* The plain and bounded kinds' tables, and the functions that work on any
* counter through a struct dj_counter_ref.
*   Every field of a counter is its type's width, so a field's place follows
* from the type: the start is at the counter's address, the value one width
* in, and a bounded counter's gaps two and three widths in. The 64-bit-class
* masters serve every width here.
*
*
* path:      /src/djinterp/c/util/counter/counter.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.11.24
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // corresponding header


//==============================================================================
// 1.  A COUNTER'S FIELDS
//==============================================================================

/**
 * @brief The unsigned type of the same width, for reading a gap as stored.
 *
 * @param[in] _type  the counter's type.
 * @return the unsigned type of its width.
 */
static enum dj_counter_type
d_internal_counter_unsigned(
    enum dj_counter_type _type
)
{
    return (enum dj_counter_type)((unsigned)_type & ~1u);
}

/**
 * @brief The address of the field `_index` widths into a counter.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @param[in] _index    0 for the start, 1 the value, 2 and 3 the gaps.
 * @return the field's address.
 */
static void*
d_internal_counter_field(
    void*                _counter,
    enum dj_counter_type _type,
    size_t               _index
)
{
    return (char*)_counter + _index * (d_internal_counter_bits(_type) / 8u);
}

/**
 * @brief d_internal_counter_field, read-only.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @param[in] _index    which field.
 * @return the field's address.
 */
static const void*
d_internal_counter_cfield(
    const void*          _counter,
    enum dj_counter_type _type,
    size_t               _index
)
{
    return (const char*)_counter
         + _index * (d_internal_counter_bits(_type) / 8u);
}

/**
 * @brief A bounded counter's gap, as stored.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @param[in] _index    2 for the lower gap, 3 for the upper.
 * @return the gap.
 */
static uint64_t
d_internal_counter_gap(
    const void*          _counter,
    enum dj_counter_type _type,
    size_t               _index
)
{
    return d_internal_counter_load64(
               d_internal_counter_cfield(_counter, _type, _index),
               d_internal_counter_unsigned(_type));
}

/**
 * @brief Cuts a 64-bit amount to the type's unsigned maximum.
 *
 * @param[in]  _type      the counter's type.
 * @param[in]  _amount    the amount.
 * @param[out] _is_whole  set to `false` when the amount was cut; not `NULL`.
 * @return the amount, at most the type's maximum.
 */
static uint64_t
d_internal_counter_amount(
    enum dj_counter_type _type,
    uint64_t             _amount,
    bool*                _is_whole
)
{
    uint64_t most = d_internal_counter_umax64(_type);

    *_is_whole = (_amount <= most);

    return (*_is_whole) ? _amount : most;
}


//==============================================================================
// 2.  THE PLAIN KIND
//==============================================================================

/**
 * @brief The unbounded kind's add.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far up.
 * @return whether the whole amount applied.
 */
static bool
d_internal_counter_plain_add(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    bool     whole;
    uint64_t amount = d_internal_counter_amount(_type, _amount, &whole);

    return d_internal_counter_add64(
               d_internal_counter_field(_counter, _type, 1), _type, amount,
               0u, 0u)
        && whole;
}

/**
 * @brief The unbounded kind's sub.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far down.
 * @return whether the whole amount applied.
 */
static bool
d_internal_counter_plain_sub(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    bool     whole;
    uint64_t amount = d_internal_counter_amount(_type, _amount, &whole);

    return d_internal_counter_sub64(
               d_internal_counter_field(_counter, _type, 1), _type, amount,
               0u, 0u)
        && whole;
}

/**
 * @brief The value back to the start: the bias cancels, so the bits copy as
 *        they are.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 */
static void
d_internal_counter_plain_reset(
    void*                _counter,
    enum dj_counter_type _type
)
{
    d_internal_counter_store64(
        d_internal_counter_field(_counter, _type, 1), _type,
        d_internal_counter_load64(_counter, _type));
}

/**
 * @brief Any kind's value: the field one width in.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @return its value.
 */
static struct dj_count
d_internal_counter_plain_value(
    const void*          _counter,
    enum dj_counter_type _type
)
{
    return d_internal_counter_count64(
               _type,
               d_internal_counter_load64(
                   d_internal_counter_cfield(_counter, _type, 1), _type));
}

/**
 * @brief Any kind's start: the field at the counter's address.
 *
 * @param[in] _counter  the counter; not `NULL`.
 * @param[in] _type     its type.
 * @return its start.
 */
static struct dj_count
d_internal_counter_plain_initial(
    const void*          _counter,
    enum dj_counter_type _type
)
{
    return d_internal_counter_count64(
               _type, d_internal_counter_load64(_counter, _type));
}

const struct dj_counter_ops d_counter_plain_ops =
{
    d_internal_counter_plain_add,
    d_internal_counter_plain_sub,
    d_internal_counter_plain_reset,
    d_internal_counter_plain_value,
    d_internal_counter_plain_initial
};


//==============================================================================
// 3.  THE BOUNDED KIND
//==============================================================================
//   The same, with the gaps read from the counter; reset, value and start are
// the plain kind's, since the first two fields are laid out alike.

/**
 * @brief The bounded kind's add.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far up.
 * @return whether the whole amount applied.
 */
static bool
d_internal_counter_bounded_add(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    bool     whole;
    uint64_t amount = d_internal_counter_amount(_type, _amount, &whole);

    return d_internal_counter_add64(
               d_internal_counter_field(_counter, _type, 1), _type, amount,
               d_internal_counter_gap(_counter, _type, 2),
               d_internal_counter_gap(_counter, _type, 3))
        && whole;
}

/**
 * @brief The bounded kind's sub.
 *
 * @param[in,out] _counter  the counter; not `NULL`.
 * @param[in]     _type     its type.
 * @param[in]     _amount   how far down.
 * @return whether the whole amount applied.
 */
static bool
d_internal_counter_bounded_sub(
    void*                _counter,
    enum dj_counter_type _type,
    uint64_t             _amount
)
{
    bool     whole;
    uint64_t amount = d_internal_counter_amount(_type, _amount, &whole);

    return d_internal_counter_sub64(
               d_internal_counter_field(_counter, _type, 1), _type, amount,
               d_internal_counter_gap(_counter, _type, 2),
               d_internal_counter_gap(_counter, _type, 3))
        && whole;
}

const struct dj_counter_ops d_counter_bounded_ops =
{
    d_internal_counter_bounded_add,
    d_internal_counter_bounded_sub,
    d_internal_counter_plain_reset,
    d_internal_counter_plain_value,
    d_internal_counter_plain_initial
};


//==============================================================================
// 4.  ANY COUNTER
//==============================================================================

bool
d_counter_ref_is_valid(
    struct dj_counter_ref _ref
)
{
    return ( (_ref.ops != NULL)     &&
             (_ref.counter != NULL) &&
             (_ref.type <= (unsigned char)D_COUNTER_I64) );
}

bool
d_counter_ref_add(
    struct dj_counter_ref _ref,
    uint64_t              _amount
)
{
    return d_counter_ref_is_valid(_ref)
        && _ref.ops->add(_ref.counter, (enum dj_counter_type)_ref.type,
                         _amount);
}

bool
d_counter_ref_sub(
    struct dj_counter_ref _ref,
    uint64_t              _amount
)
{
    return d_counter_ref_is_valid(_ref)
        && _ref.ops->sub(_ref.counter, (enum dj_counter_type)_ref.type,
                         _amount);
}

bool
d_counter_ref_step(
    struct dj_counter_ref _ref,
    int64_t               _amount
)
{
    // -(_amount + 1) + 1 is INT64_MIN's magnitude without overflowing
    return (_amount >= 0)
        ? d_counter_ref_add(_ref, (uint64_t)_amount)
        : d_counter_ref_sub(_ref, (uint64_t)(-(_amount + 1)) + 1u);
}

bool
d_counter_ref_merge(
    struct dj_counter_ref _destination,
    struct dj_counter_ref _source
)
{
    struct dj_count now;
    struct dj_count start;
    uint64_t        moved;
    bool            up;

    if ( (!d_counter_ref_is_valid(_destination)) ||
         (!d_counter_ref_is_valid(_source)) )
    {
        return false;
    }

    now   = d_counter_ref_value(_source);
    start = d_counter_ref_initial(_source);

    // now - start, as a direction and a magnitude: two values of one type
    // differ by at most its unsigned maximum, which 64 bits hold
    if (now.negative == start.negative)
    {
        up    = (now.magnitude >= start.magnitude) != now.negative;
        moved = (now.magnitude >= start.magnitude)
                    ? (now.magnitude - start.magnitude)
                    : (start.magnitude - now.magnitude);
    }
    else
    {
        up    = start.negative;
        moved = now.magnitude + start.magnitude;
    }

    return up ? d_counter_ref_add(_destination, moved)
              : d_counter_ref_sub(_destination, moved);
}

void
d_counter_ref_reset(
    struct dj_counter_ref _ref
)
{
    if (d_counter_ref_is_valid(_ref))
    {
        _ref.ops->reset(_ref.counter, (enum dj_counter_type)_ref.type);
    }
}

struct dj_count
d_counter_ref_value(
    struct dj_counter_ref _ref
)
{
    struct dj_count none = { 0u, false };

    return d_counter_ref_is_valid(_ref)
        ? _ref.ops->value(_ref.counter, (enum dj_counter_type)_ref.type)
        : none;
}

struct dj_count
d_counter_ref_initial(
    struct dj_counter_ref _ref
)
{
    struct dj_count none = { 0u, false };

    return d_counter_ref_is_valid(_ref)
        ? _ref.ops->initial(_ref.counter, (enum dj_counter_type)_ref.type)
        : none;
}

int64_t
d_counter_ref_value_i64(
    struct dj_counter_ref _ref
)
{
    struct dj_count count = d_counter_ref_value(_ref);

    if (count.negative)
    {
        // a magnitude of 2^63 is INT64_MIN; less fits once negated
        return (count.magnitude > (uint64_t)INT64_MAX)
            ? INT64_MIN
            : -(int64_t)count.magnitude;
    }

    return (count.magnitude > (uint64_t)INT64_MAX)
        ? INT64_MAX
        : (int64_t)count.magnitude;
}

struct dj_count
d_count_of_i64(
    int64_t _value
)
{
    struct dj_count count;

    count.negative  = (_value < 0);
    count.magnitude = count.negative ? (uint64_t)(-(_value + 1)) + 1u
                                     : (uint64_t)_value;

    return count;
}

int
d_count_compare(
    struct dj_count _a,
    struct dj_count _b
)
{
    // a zero magnitude is never negative, so the signs order the counts
    if (_a.negative != _b.negative)
    {
        return _a.negative ? -1 : 1;
    }

    if (_a.magnitude == _b.magnitude)
    {
        return 0;
    }

    // both negative: the greater magnitude is the lesser count
    return ( (_a.magnitude < _b.magnitude) != _a.negative ) ? -1 : 1;
}
