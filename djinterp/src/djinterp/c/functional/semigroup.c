/*******************************************************************************
* djinterp [functional]                                              semigroup.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/functional/semigroup.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/semigroup.h"  // corresponding header
// std
#include <string.h>  // memcpy


/**
 * @brief Keeps the left operand. Associative, and has no identity: no value `e`
 *        satisfies `first(e, x) == x` for two distinct values of `x`, since
 *        `first(e, x)` is `e` for every `x`.
 *
 * @param[in]     _semigroup  the receiver, supplying the width.
 * @param[in,out] _result     destination; may alias `_left`.
 * @param[in]     _left       the operand kept.
 * @param[in]     _right      the operand discarded.
 */
static
void
d_internal_semigroup_mappend_first(
    const struct dj_semigroup* _semigroup,
    void*                      _result,
    const void*                _left,
    const void*                _right
)
{
    (void)_right;

    // a NULL receiver or operand leaves the destination alone
    if ( (!_semigroup)  ||
         (!_result)     ||
         (!_left)       )
    {
        return;
    }

    // aliasing the destination onto the kept operand makes this a no-op
    if (_result != _left)
    {
        memcpy(_result,
               _left,
               _semigroup->value_size);
    }

    return;
}

/**
 * @brief Keeps the right operand. Associative, and likewise has no identity.
 *
 * @param[in]     _semigroup  the receiver, supplying the width.
 * @param[in,out] _result     destination; may alias `_left`.
 * @param[in]     _left       the operand discarded.
 * @param[in]     _right      the operand kept.
 */
static
void
d_internal_semigroup_mappend_last(
    const struct dj_semigroup* _semigroup,
    void*                      _result,
    const void*                _left,
    const void*                _right
)
{
    (void)_left;

    // a NULL receiver or operand leaves the destination alone
    if ( (!_semigroup)  ||
         (!_result)     ||
         (!_right)      )
    {
        return;
    }

    memcpy(_result,
           _right,
           _semigroup->value_size);

    return;
}

/**
 * @brief The reducer step of a semigroup: combines the accumulator with the
 *        incoming element in place. This is the whole bridge between the
 *        algebra and the dataflow layer, and it is why `mappend` permits
 *        `_result` to alias `_left`.
 *
 * @param[in,out] _state    the reducing state whose accumulator is combined
 *                          into.
 * @param[in]     _element  the incoming element.
 * @param[in]     _context  the borrowed `dj_semigroup` supplying the combine.
 */
static
void
d_internal_semigroup_step(
    struct dj_reducing_state* _state,
    const void*               _element,
    void*                     _context
)
{

    // a NULL state, semigroup, or element is a caller error
    if ( (!_state)    ||
         (!_context)  ||
         (!_element) )
    {
        return;
    }

    const struct dj_semigroup* semigroup = (const struct dj_semigroup*)_context;

    // an unset combine, or no accumulator, leaves the fold as it was
    if ( (!semigroup->mappend) ||
         (!_state->accumulator) )
    {
        return;
    }

    semigroup->mappend(semigroup,
                       _state->accumulator,
                       _state->accumulator,
                       _element);

    return;
}

/*
d_semigroup_make
  Builds a semigroup from a combine, its configuration, and its width.
*/
struct dj_semigroup
d_semigroup_make(
    fn_mappend _mappend,
    void*      _context,
    size_t     _value_size
)
{
    struct dj_semigroup semigroup = {0};

    semigroup.mappend    = _mappend;
    semigroup.context    = _context;
    semigroup.value_size = _value_size;

    return semigroup;
}

/*
d_semigroup_is_valid
  Reports whether a semigroup carries a callable combine over a non-zero width.
*/
bool
d_semigroup_is_valid(
    const struct dj_semigroup* _semigroup
)
{
    // a NULL semigroup is not valid
    if (!_semigroup)
    {
        return false;
    }

    return ( (_semigroup->mappend != NULL) &&
             (_semigroup->value_size != 0) );
}

/*
d_mappend
  Combines two values through a semigroup. This is Haskell's `<>`, and the free
function the C++ face exposes under the same name.
*/
bool
d_mappend(
    const struct dj_semigroup* _semigroup,
    void*                      _result,
    const void*                _left,
    const void*                _right
)
{
    // an unusable request combines nothing
    if ( (!d_semigroup_is_valid(_semigroup))  ||
         (!_result)                           ||
         (!_left)                             ||
         (!_right)                            )
    {
        return false;
    }

    _semigroup->mappend(_semigroup,
                        _result,
                        _left,
                        _right);

    return true;
}

/*
d_semigroup_reducer
  Lifts a semigroup into a reducer whose accumulator is combined in place. The
semigroup is borrowed, not copied, and must outlive the reducer. Because the
result is an ordinary `dj_reducer`, a semigroup fold is drivable by every driver
in the subframework: over an array, over a producer, or as the sink of a
transducer chain.
*/
struct dj_reducer
d_semigroup_reducer(
    const struct dj_semigroup* _semigroup
)
{
    // an unusable semigroup yields an invalid reducer
    if (!d_semigroup_is_valid(_semigroup))
    {
        return d_reducer_make(NULL,
                              NULL);
    }

    return d_reducer_make(&d_internal_semigroup_step,
                          (void*)_semigroup);
}

/*
d_semigroup_reduce
  Combines a non-empty array left to right, seeding the accumulator from the
first element. A semigroup has no identity, so an empty array has no result and
is reported as a failure rather than given one. This is the operational
difference from `d_mconcat`, which answers `mempty` on an empty array.
*/
bool
d_semigroup_reduce(
    const struct dj_semigroup* _semigroup,
    const void*                _elements,
    size_t                     _count,
    void*                      _accumulator
)
{
    // an empty array has no result, because there is no identity to return
    if ( (!d_semigroup_is_valid(_semigroup))  ||
         (!_elements)                         ||
         (!_accumulator)                      ||
         (_count == 0)                        )
    {
        return false;
    }

    const unsigned char* base = (const unsigned char*)_elements;

    memcpy(_accumulator,
           base,
           _semigroup->value_size);

    // a single element is already its own combination
    if (_count == 1)
    {
        return true;
    }

    struct dj_reducer reducer = d_semigroup_reducer(_semigroup);

    struct dj_reducing_state state = {0};

    d_reducing_state_init(&state,
                          _accumulator);
    d_reducer_drive_array(&reducer,
                          &state,
                          (const void*)(base + _semigroup->value_size),
                          _count - 1,
                          _semigroup->value_size);

    return true;
}

/*
d_semigroup_first
  The semigroup that keeps the left operand. Size-generic, and deliberately
without an identity: it is a semigroup and not a monoid, which is the
distinction the two protocols exist to separate.
*/
struct dj_semigroup
d_semigroup_first(
    size_t _value_size
)
{
    // a zero width has nothing to keep
    if (_value_size == 0)
    {
        return d_semigroup_make(NULL,
                                NULL,
                                0);
    }

    return d_semigroup_make(&d_internal_semigroup_mappend_first,
                            NULL,
                            _value_size);
}

/*
d_semigroup_last
  The semigroup that keeps the right operand. Size-generic, and likewise without
an identity.
*/
struct dj_semigroup
d_semigroup_last(
    size_t _value_size
)
{
    // a zero width has nothing to keep
    if (_value_size == 0)
    {
        return d_semigroup_make(NULL,
                                NULL,
                                0);
    }

    return d_semigroup_make(&d_internal_semigroup_mappend_last,
                            NULL,
                            _value_size);
}
