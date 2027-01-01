/*******************************************************************************
* djinterp [functional]                                               foldable.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/functional/foldable.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/foldable.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL


/**
 * @brief The Foldable instance for a plain array.
 *
 * @param[in]     _carrier  a `dj_array_carrier`.
 * @param[in]     _reducer  the reducer to fold into.
 * @param[in,out] _state    the reducing state.
 * @return The number of elements delivered.
 */
static
size_t
d_internal_foldable_drive_array(
    const void*               _carrier,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
)
{

    // a NULL carrier delivers nothing
    if (!_carrier)
    {
        return 0;
    }

    const struct dj_array_carrier* carrier =
        (const struct dj_array_carrier*)_carrier;

    return d_reducer_drive_array(_reducer,
                                 _state,
                                 carrier->elements,
                                 carrier->count,
                                 carrier->element_size);
}

/**
 * @brief The Foldable instance for `maybe`: 0 or 1 elements.
 *
 * @param[in]     _carrier  a `struct dj_maybe`.
 * @param[in]     _reducer  the reducer to fold into.
 * @param[in,out] _state    the reducing state.
 * @return 1 for a just, 0 for a nothing.
 */
static
size_t
d_internal_foldable_drive_maybe(
    const void*               _carrier,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
)
{
    // a NULL carrier delivers nothing
    if (!_carrier)
    {
        return 0;
    }

    return d_maybe_drive((const struct dj_maybe*)_carrier,
                         _reducer,
                         _state);
}

/**
 * @brief The Foldable instance for `result`: the success arm only.
 *
 * @param[in]     _carrier  a `struct dj_result`.
 * @param[in]     _reducer  the reducer to fold into.
 * @param[in,out] _state    the reducing state.
 * @return 1 for an ok, 0 for an err.
 */
static
size_t
d_internal_foldable_drive_result(
    const void*               _carrier,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
)
{
    // a NULL carrier delivers nothing
    if (!_carrier)
    {
        return 0;
    }

    return d_result_drive((const struct dj_result*)_carrier,
                          _reducer,
                          _state);
}

/**
 * @brief The Foldable instance for a producer. Draining is destructive, so a
 *        producer may be folded only once - which is a property of the carrier,
 *        not of Foldable.
 *
 * @param[in]     _carrier  a `dj_producer_carrier`.
 * @param[in]     _reducer  the reducer to fold into.
 * @param[in,out] _state    the reducing state.
 * @return The number of values pulled.
 */
static
size_t
d_internal_foldable_drive_producer(
    const void*               _carrier,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
)
{

    // a NULL carrier delivers nothing
    if (!_carrier)
    {
        return 0;
    }

    const struct dj_producer_carrier* carrier =
        (const struct dj_producer_carrier*)_carrier;

    return d_producer_drive(carrier->producer,
                            _reducer,
                            _state,
                            carrier->scratch);
}

/**
 * @brief Counts everything delivered, which is how `length` is expressed as a
 *        fold.
 *
 * @param[in,out] _state    the reducing state; its accumulator must point at a
 *                          `size_t`.
 * @param[in]     _element  the incoming element, unused beyond its arrival.
 * @param[in]     _context  unused.
 */
static
void
d_internal_foldable_count_step(
    struct dj_reducing_state* _state,
    const void*               _element,
    void*                     _context
)
{
    (void)_element;
    (void)_context;

    // a NULL state or accumulator is a caller error
    if ( (!_state)               ||
         (!_state->accumulator)  )
    {
        return;
    }

    *(size_t*)_state->accumulator = (*(size_t*)_state->accumulator) + 1;

    return;
}

/**
 * @brief Latches on the first element delivered, which is how `is_empty` avoids
 *        draining the whole carrier.
 *
 * @param[in,out] _state    the reducing state; its accumulator must point at a
 *                          `bool`.
 * @param[in]     _element  the incoming element, unused beyond its arrival.
 * @param[in]     _context  unused.
 */
static
void
d_internal_foldable_first_step(
    struct dj_reducing_state* _state,
    const void*               _element,
    void*                     _context
)
{
    (void)_element;
    (void)_context;

    // a NULL state or accumulator is a caller error
    if ( (!_state) ||
         (!_state->accumulator) )
    {
        return;
    }

    *(bool*)_state->accumulator = false;

    _state->done = true;

    return;
}

/**
 * @brief The Alternative choice for `maybe`.
 *
 * @param[in]  _first   a `struct dj_maybe`.
 * @param[in]  _second  a `struct dj_maybe`.
 * @param[out] _out     a `struct dj_maybe` to write through.
 * @return A boolean value corresponding to whether the result holds a value.
 */
static
bool
d_internal_alternative_alt_maybe(
    const void* _first,
    const void* _second,
    void*       _out
)
{
    return d_maybe_alt((const struct dj_maybe*)_first,
                       (const struct dj_maybe*)_second,
                       (struct dj_maybe*)_out);
}

/**
 * @brief The Alternative identity for `maybe`.
 *
 * @param[out] _out  a `struct dj_maybe` to write through.
 * @return A boolean value corresponding to whether the cell was marked empty.
 */
static
bool
d_internal_alternative_aempty_maybe(
    void* _out
)
{
    return d_maybe_aempty((struct dj_maybe*)_out);
}

/*
d_foldable_array
  The Foldable dictionary for a plain array. Its carrier is a
`dj_array_carrier`.
*/
struct dj_foldable
d_foldable_array(
    size_t _element_size
)
{
    struct dj_foldable foldable = {0};

    foldable.drive        = &d_internal_foldable_drive_array;
    foldable.element_size = _element_size;

    return foldable;
}

/*
d_foldable_maybe
  The Foldable dictionary for `maybe`. Its carrier is a `struct dj_maybe`.
*/
struct dj_foldable
d_foldable_maybe(
    size_t _element_size
)
{
    struct dj_foldable foldable = {0};

    foldable.drive        = &d_internal_foldable_drive_maybe;
    foldable.element_size = _element_size;

    return foldable;
}

/*
d_foldable_result
  The Foldable dictionary for `result`. Its carrier is a `struct dj_result`, and
it yields the success arm only - an error is an empty sequence, not a failure.
*/
struct dj_foldable
d_foldable_result(
    size_t _element_size
)
{
    struct dj_foldable foldable = {0};

    foldable.drive        = &d_internal_foldable_drive_result;
    foldable.element_size = _element_size;

    return foldable;
}

/*
d_foldable_producer
  The Foldable dictionary for a producer. Its carrier is a
`dj_producer_carrier`, and folding it consumes it.
*/
struct dj_foldable
d_foldable_producer(
    size_t _element_size
)
{
    struct dj_foldable foldable = {0};

    foldable.drive        = &d_internal_foldable_drive_producer;
    foldable.element_size = _element_size;

    return foldable;
}

/*
d_foldable_is_valid
  Reports whether a dictionary carries a usable drive.
*/
bool
d_foldable_is_valid(
    const struct dj_foldable* _foldable
)
{
    // a NULL dictionary is not valid
    if (!_foldable)
    {
        return false;
    }

    return ( (_foldable->drive != NULL) &&
             (_foldable->element_size != 0) );
}

/*
d_foldable_drive
  Pushes a carrier's elements at a reducer through its dictionary. Every other
operation in this header is this call plus a tier 1 reducer.
*/
size_t
d_foldable_drive(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state
)
{
    // an unusable dictionary delivers nothing
    if (!d_foldable_is_valid(_foldable))
    {
        return 0;
    }

    return _foldable->drive(_carrier,
                            _reducer,
                            _state);
}

/*
d_foldable_length
  Counts a carrier's elements, as a fold. For a producer this drains it.
*/
size_t
d_foldable_length(
    const struct dj_foldable* _foldable,
    const void*               _carrier
)
{
    struct dj_reducer reducer = d_reducer_make(&d_internal_foldable_count_step,
                                               NULL);

    struct dj_reducing_state state = {0};
    size_t                   total = 0;

    d_reducing_state_init(&state,
                          &total);
    d_foldable_drive(_foldable,
                     _carrier,
                     &reducer,
                     &state);

    return total;
}

/*
d_foldable_is_empty
  Reports whether a carrier yields no elements, latching on the first one so a
long or unbounded carrier is not drained to answer.
*/
bool
d_foldable_is_empty(
    const struct dj_foldable* _foldable,
    const void*               _carrier
)
{
    bool empty = true;
    struct dj_reducer reducer = d_reducer_make(&d_internal_foldable_first_step,
                                               NULL);

    struct dj_reducing_state state = {0};

    d_reducing_state_init(&state,
                          &empty);
    d_foldable_drive(_foldable,
                     _carrier,
                     &reducer,
                     &state);

    return empty;
}

/*
d_foldable_fold
  Folds a carrier through a plain fold step.
*/
bool
d_foldable_fold(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    void*                     _accumulator,
    fn_fold                   _step,
    void*                     _context
)
{
    // an unusable request folds nothing
    if ( (!d_foldable_is_valid(_foldable))  ||
         (!_accumulator)                    ||
         (!_step)                           )
    {
        return false;
    }

    struct dj_fold_binding binding = {0};

    binding.step    = _step;
    binding.context = _context;

    struct dj_reducer reducer = d_reducer_from_fold(&binding);

    struct dj_reducing_state state = {0};

    d_reducing_state_init(&state,
                          _accumulator);
    d_foldable_drive(_foldable,
                     _carrier,
                     &reducer,
                     &state);

    return true;
}

/*
d_foldable_any
  Reports whether any element of a carrier satisfies a predicate, short-circuit
included: the quantifier's latch stops the carrier's own drive.
*/
bool
d_foldable_any(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    fn_predicate              _predicate,
    void*                     _context
)
{
    bool answer = false;

    // an unusable request answers vacuously
    if (!_predicate)
    {
        return answer;
    }

    struct dj_quantifier quantifier = {0};

    quantifier.predicate = _predicate;
    quantifier.context   = _context;
    quantifier.kind      = D_QUANTIFIER_ANY;

    struct dj_reducer reducer = d_reducer_from_quantifier(&quantifier);

    struct dj_reducing_state state = {0};

    d_reducing_state_init(&state,
                          &answer);
    d_foldable_drive(_foldable,
                     _carrier,
                     &reducer,
                     &state);

    return answer;
}

/*
d_foldable_all
  Reports whether every element of a carrier satisfies a predicate. Vacuously
true over an empty carrier.
*/
bool
d_foldable_all(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    fn_predicate              _predicate,
    void*                     _context
)
{
    bool answer = true;

    // an unusable request answers vacuously
    if (!_predicate)
    {
        return answer;
    }

    struct dj_quantifier quantifier = {0};

    quantifier.predicate = _predicate;
    quantifier.context   = _context;
    quantifier.kind      = D_QUANTIFIER_ALL;

    struct dj_reducer reducer = d_reducer_from_quantifier(&quantifier);

    struct dj_reducing_state state = {0};

    d_reducing_state_init(&state,
                          &answer);
    d_foldable_drive(_foldable,
                     _carrier,
                     &reducer,
                     &state);

    return answer;
}

/*
d_foldable_mconcat
  Folds a carrier under a monoid. This is the join of all three tiers: the
carrier comes from tier 2, the monoid from tier 1, the dictionary from tier 3,
and none of them knows about the others.
*/
bool
d_foldable_mconcat(
    const struct dj_foldable* _foldable,
    const void*               _carrier,
    const struct dj_monoid*   _monoid,
    void*                     _out
)
{
    // an unusable request writes nothing
    if ( (!d_foldable_is_valid(_foldable))  ||
         (!d_monoid_is_valid(_monoid))      ||
         (!_out)                            )
    {
        return false;
    }

    // the carrier's elements and the monoid's values must be the same width
    if (_foldable->element_size != _monoid->semigroup.value_size)
    {
        return false;
    }

    // seeding with the identity is what makes the empty carrier answerable
    _monoid->mempty(_monoid,
                    _out);

    struct dj_reducer reducer = d_monoid_reducer(_monoid);

    struct dj_reducing_state state = {0};

    d_reducing_state_init(&state,
                          _out);
    d_foldable_drive(_foldable,
                     _carrier,
                     &reducer,
                     &state);

    return true;
}

/*
d_alternative_maybe
  The Alternative dictionary for `maybe`. Its carrier is a `struct dj_maybe`.
  Note that `producer` is also an Alternative in Table 7.3 and has no instance
here: `d_producer_alt` needs caller-owned concat state, and a signature of three
`void*` has nowhere to put it. That is the same shape of problem as the
semigroup's width, and it should be solved the same way - by giving the carrier
a struct that carries its state - rather than by a file-static.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_alternative
d_alternative_maybe(void)
{
    struct dj_alternative alternative = {0};

    alternative.alt    = &d_internal_alternative_alt_maybe;
    alternative.aempty = &d_internal_alternative_aempty_maybe;

    return alternative;
}

/*
d_alternative_is_valid
  Reports whether a dictionary carries both operations.
*/
bool
d_alternative_is_valid(
    const struct dj_alternative* _alternative
)
{
    // a NULL dictionary is not valid
    if (!_alternative)
    {
        return false;
    }

    return ( (_alternative->alt != NULL) &&
             (_alternative->aempty != NULL) );
}

/*
d_alternative_alt
  The Alternative choice, through a dictionary.
*/
bool
d_alternative_alt(
    const struct dj_alternative* _alternative,
    const void*                  _first,
    const void*                  _second,
    void*                        _out
)
{
    // an unusable dictionary chooses nothing
    if (!d_alternative_is_valid(_alternative))
    {
        return false;
    }

    return _alternative->alt(_first,
                             _second,
                             _out);
}

/*
d_alternative_aempty
  The Alternative identity, through a dictionary.
*/
bool
d_alternative_aempty(
    const struct dj_alternative* _alternative,
    void*                        _out
)
{
    // an unusable dictionary writes nothing
    if (!d_alternative_is_valid(_alternative))
    {
        return false;
    }

    return _alternative->aempty(_out);
}
