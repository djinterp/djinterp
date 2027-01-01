/*******************************************************************************
* djinterp [functional]                                                functor.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/functional/functor.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/functor.h"  // corresponding header
// std
#include <stddef.h>  // NULL


/**
 * @brief The Functor instance for `maybe`. The two carriers are both `struct
 *        dj_maybe`, holding whatever widths their cells declared, which is why
 *        no monomorphisation is needed.
 *
 * @param[in]  _in         a `struct dj_maybe`.
 * @param[out] _out        a `struct dj_maybe` to write through.
 * @param[in]  _transform  the mapping.
 * @param[in]  _context    context forwarded to `_transform`.
 * @return A boolean value corresponding to whether the output was left
 *         definite.
 */
static
bool
d_internal_functor_map_maybe(
    const void*    _in,
    void*          _out,
    fn_transformer _transform,
    void*          _context
)
{
    return d_maybe_map((const struct dj_maybe*)_in,
                       (struct dj_maybe*)_out,
                       _transform,
                       _context);
}

/**
 * @brief The Functor instance for `result`, mapping the success arm only.
 *
 * @param[in]  _in         a `struct dj_result`.
 * @param[out] _out        a `struct dj_result` to write through.
 * @param[in]  _transform  the mapping.
 * @param[in]  _context    context forwarded to `_transform`.
 * @return A boolean value corresponding to whether the output was left
 *         definite.
 */
static
bool
d_internal_functor_map_result(
    const void*    _in,
    void*          _out,
    fn_transformer _transform,
    void*          _context
)
{
    return d_result_map((const struct dj_result*)_in,
                        (struct dj_result*)_out,
                        _transform,
                        _context);
}

/**
 * @brief `pure` for `maybe`: a value becomes a just.
 *
 * @param[out] _out    a `struct dj_maybe` to write through.
 * @param[in]  _value  the value to embed.
 * @return A boolean value corresponding to whether the value was stored.
 */
static
bool
d_internal_applicative_pure_maybe(
    void*       _out,
    const void* _value
)
{
    return d_maybe_just((struct dj_maybe*)_out,
                        _value);
}

/**
 * @brief `pure` for `result`: a value becomes an ok.
 *
 * @param[out] _out    a `struct dj_result` to write through.
 * @param[in]  _value  the value to embed.
 * @return A boolean value corresponding to whether the value was stored.
 */
static
bool
d_internal_applicative_pure_result(
    void*       _out,
    const void* _value
)
{
    return d_result_ok((struct dj_result*)_out,
                       _value);
}

/**
 * @brief `map2` for `maybe`: the combine runs only when both cells hold a
 *        value, and the result is nothing otherwise. This is where the "effects
 *        are collected" character of Applicative shows up - absence on either
 *        side propagates without either side knowing about the other.
 *
 * @param[in]  _first    a `struct dj_maybe`.
 * @param[in]  _second   a `struct dj_maybe`.
 * @param[out] _out      a `struct dj_maybe` to write through.
 * @param[in]  _combine  the binary function.
 * @param[in]  _context  context forwarded to `_combine`.
 * @return A boolean value corresponding to whether the output holds a value.
 */
static
bool
d_internal_applicative_map2_maybe(
    const void* _first,
    const void* _second,
    void*       _out,
    fn_zipper   _combine,
    void*       _context
)
{
    const struct dj_maybe* first  = (const struct dj_maybe*)_first;
    const struct dj_maybe* second = (const struct dj_maybe*)_second;
    struct dj_maybe*       out    = (struct dj_maybe*)_out;

    // an unusable request leaves the destination alone
    if ( (!d_maybe_is_valid(out)) ||
         (!_combine)              )
    {
        return false;
    }

    // absence on either side propagates
    if ( (!d_maybe_is_just(first)) ||
         (!d_maybe_is_just(second)) )
    {
        d_maybe_nothing(out);

        return false;
    }

    // a combine that declines yields nothing rather than a stale value
    if (!_combine(first->value,
                  second->value,
                  out->value,
                  _context))
    {
        d_maybe_nothing(out);

        return false;
    }

    *(out->has_value) = true;

    return true;
}

/**
 * @brief `map2` for `result`: the combine runs only when both carriers hold a
 *        success, and the FIRST error wins otherwise. Left-biased error
 *        selection is the choice that makes a chain of validations report the
 *        earliest failure.
 *
 * @param[in]  _first    a `struct dj_result`.
 * @param[in]  _second   a `struct dj_result`.
 * @param[out] _out      a `struct dj_result` to write through.
 * @param[in]  _combine  the binary function.
 * @param[in]  _context  context forwarded to `_combine`.
 * @return A boolean value corresponding to whether the output holds a success.
 */
static
bool
d_internal_applicative_map2_result(
    const void* _first,
    const void* _second,
    void*       _out,
    fn_zipper   _combine,
    void*       _context
)
{
    const struct dj_result* first  = (const struct dj_result*)_first;
    const struct dj_result* second = (const struct dj_result*)_second;
    struct dj_result*       out    = (struct dj_result*)_out;

    // an unusable request leaves the destination alone
    if ( (!d_result_is_valid(out)) ||
         (!_combine)               )
    {
        return false;
    }

    // the earliest error wins, so a validation chain reports the first failure
    if (!d_result_is_ok(first))
    {
        d_result_err(out,
                     first->payload);

        return false;
    }

    if (!d_result_is_ok(second))
    {
        d_result_err(out,
                     second->payload);

        return false;
    }

    // a combine that declines leaves the destination untouched
    if (!_combine(first->payload,
                  second->payload,
                  out->payload,
                  _context))
    {
        return false;
    }

    *(out->is_ok) = true;

    return true;
}

/**
 * @brief The Monad instance for `maybe`. The Kleisli arrow is type-erased over
 *        the output carrier, so one arrow shape serves every carrier.
 *
 * @param[in]  _in       a `struct dj_maybe`.
 * @param[out] _out      a `struct dj_maybe` to write through.
 * @param[in]  _arrow    the Kleisli arrow.
 * @param[in]  _context  context forwarded to `_arrow`.
 * @return A boolean value corresponding to whether the output was left
 *         definite.
 */
static
bool
d_internal_monad_bind_maybe(
    const void* _in,
    void*       _out,
    fn_kleisli  _arrow,
    void*       _context
)
{
    const struct dj_maybe* in  = (const struct dj_maybe*)_in;
    struct dj_maybe*       out = (struct dj_maybe*)_out;

    // an unusable request leaves the destination alone
    if ( (!d_maybe_is_valid(in))   ||
         (!d_maybe_is_valid(out))  ||
         (!_arrow)                 )
    {
        return false;
    }

    // an empty input short-circuits without calling the arrow
    if (!d_maybe_is_just(in))
    {
        return d_maybe_nothing(out);
    }

    _arrow(in->value,
           out,
           _context);

    return true;
}

/**
 * @brief The Monad instance for `result`. An error short-circuits and is
 *        carried across unchanged.
 *
 * @param[in]  _in       a `struct dj_result`.
 * @param[out] _out      a `struct dj_result` to write through.
 * @param[in]  _arrow    the Kleisli arrow.
 * @param[in]  _context  context forwarded to `_arrow`.
 * @return A boolean value corresponding to whether the output was left
 *         definite.
 */
static
bool
d_internal_monad_bind_result(
    const void* _in,
    void*       _out,
    fn_kleisli  _arrow,
    void*       _context
)
{
    const struct dj_result* in  = (const struct dj_result*)_in;
    struct dj_result*       out = (struct dj_result*)_out;

    // an unusable request leaves the destination alone
    if ( (!d_result_is_valid(in))   ||
         (!d_result_is_valid(out))  ||
         (!_arrow)                  )
    {
        return false;
    }

    // an error short-circuits without calling the arrow
    if (!d_result_is_ok(in))
    {
        return d_result_err(out,
                            in->payload);
    }

    _arrow(in->payload,
           out,
           _context);

    return true;
}

/*
d_functor_maybe
  The Functor dictionary for `maybe`. Its carriers are `struct dj_maybe`.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_functor
d_functor_maybe(void)
{
    struct dj_functor functor = {0};

    functor.map = &d_internal_functor_map_maybe;

    return functor;
}

/*
d_functor_result
  The Functor dictionary for `result`. Its carriers are `struct dj_result`, and
the mapping touches the success arm only.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_functor
d_functor_result(void)
{
    struct dj_functor functor = {0};

    functor.map = &d_internal_functor_map_result;

    return functor;
}

/*
d_functor_is_valid
  Reports whether a Functor dictionary carries a mapping.
*/
bool
d_functor_is_valid(
    const struct dj_functor* _functor
)
{
    // a NULL dictionary is not valid
    if (!_functor)
    {
        return false;
    }

    return (_functor->map != NULL);
}

/*
d_applicative_maybe
  The Applicative dictionary for `maybe`.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_applicative
d_applicative_maybe(void)
{
    struct dj_applicative applicative = {0};

    applicative.pure = &d_internal_applicative_pure_maybe;
    applicative.map2 = &d_internal_applicative_map2_maybe;

    return applicative;
}

/*
d_applicative_result
  The Applicative dictionary for `result`, with left-biased error selection.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_applicative
d_applicative_result(void)
{
    struct dj_applicative applicative = {0};

    applicative.pure = &d_internal_applicative_pure_result;
    applicative.map2 = &d_internal_applicative_map2_result;

    return applicative;
}

/*
d_applicative_is_valid
  Reports whether an Applicative dictionary carries both operations.
*/
bool
d_applicative_is_valid(
    const struct dj_applicative* _applicative
)
{
    // a NULL dictionary is not valid
    if (!_applicative)
    {
        return false;
    }

    return ( (_applicative->pure != NULL) &&
             (_applicative->map2 != NULL) );
}

/*
d_monad_maybe
  The Monad dictionary for `maybe`.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_monad
d_monad_maybe(void)
{
    struct dj_monad monad = {0};

    monad.unit = &d_internal_applicative_pure_maybe;
    monad.bind = &d_internal_monad_bind_maybe;

    return monad;
}

/*
d_monad_result
  The Monad dictionary for `result`.

Parameter(s):
  none.
Return:
  A dictionary by value.
*/
struct dj_monad
d_monad_result(void)
{
    struct dj_monad monad = {0};

    monad.unit = &d_internal_applicative_pure_result;
    monad.bind = &d_internal_monad_bind_result;

    return monad;
}

/*
d_monad_is_valid
  Reports whether a Monad dictionary carries both operations.
*/
bool
d_monad_is_valid(
    const struct dj_monad* _monad
)
{
    // a NULL dictionary is not valid
    if (!_monad)
    {
        return false;
    }

    return ( (_monad->unit != NULL) &&
             (_monad->bind != NULL) );
}

/*
d_functor_map
  Applies a Functor's mapping through its dictionary.
*/
bool
d_functor_map(
    const struct dj_functor* _functor,
    const void*              _in,
    void*                    _out,
    fn_transformer           _transform,
    void*                    _context
)
{
    // an unusable dictionary maps nothing
    if (!d_functor_is_valid(_functor))
    {
        return false;
    }

    return _functor->map(_in,
                         _out,
                         _transform,
                         _context);
}

/*
d_applicative_pure
  Embeds a value through an Applicative's dictionary.
*/
bool
d_applicative_pure(
    const struct dj_applicative* _applicative,
    void*                        _out,
    const void*                  _value
)
{
    // an unusable dictionary embeds nothing
    if (!d_applicative_is_valid(_applicative))
    {
        return false;
    }

    return _applicative->pure(_out,
                              _value);
}

/*
d_applicative_map2
  Lifts a binary function over two carriers through an Applicative's dictionary.
*/
bool
d_applicative_map2(
    const struct dj_applicative* _applicative,
    const void*                  _first,
    const void*                  _second,
    void*                        _out,
    fn_zipper                    _combine,
    void*                        _context
)
{
    // an unusable dictionary lifts nothing
    if (!d_applicative_is_valid(_applicative))
    {
        return false;
    }

    return _applicative->map2(_first,
                              _second,
                              _out,
                              _combine,
                              _context);
}

/*
d_monad_unit
  Embeds a value through a Monad's dictionary. The same operation as
`d_applicative_pure`, reachable without the Applicative dictionary.
*/
bool
d_monad_unit(
    const struct dj_monad* _monad,
    void*                  _out,
    const void*            _value
)
{
    // an unusable dictionary embeds nothing
    if (!d_monad_is_valid(_monad))
    {
        return false;
    }

    return _monad->unit(_out,
                        _value);
}

/*
d_monad_bind
  Sequences a Kleisli arrow through a Monad's dictionary.
*/
bool
d_monad_bind(
    const struct dj_monad* _monad,
    const void*            _in,
    void*                  _out,
    fn_kleisli             _arrow,
    void*                  _context
)
{
    // an unusable dictionary sequences nothing
    if (!d_monad_is_valid(_monad))
    {
        return false;
    }

    return _monad->bind(_in,
                        _out,
                        _arrow,
                        _context);
}
