/*******************************************************************************
* djinterp [option]                                     option_override_common.c
*
*   Implementation of the merge engine and the named policies. See
* option_override_common.h for the rationale and for the algebraic laws.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/option/option_override_common.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../inc/djinterp/c/option/option_override_common.h"  // corresponding header
// std
#include <string.h>  // memset


//==============================================================================
// 1.  THE NAMED POLICY HOOKS
//==============================================================================
//
//   Each hook copies a cell and, where the cell carries a value, its bytes.
// The engine has already sized `_out_value` to the cell's own width, so the
// hooks never check it.

/**
 * @brief Copies a cell into the output, with its value's bytes, for a hook to
 *        return.
 *
 * @param[in]  _from         the cell elected.
 * @param[in]  _from_values  its value block.
 * @param[out] _out          the copy.
 * @param[out] _out_bytes    its value's bytes; may be null.
 * @return D_OPTION_KEEP.
 *
 * The copy's offset is zeroed: the engine assigns the real one when the cell
 * joins the output set, so a hook must not carry the source's.
 */
static
int32_t
d_internal_elect(
    const struct dj_option* _from,
    const unsigned char*    _from_values,
    struct dj_option*       _out,
    const void**            _out_bytes
)
{
    *_out = *_from;

    //   the engine assigns the real offset when the cell joins the output set,
    // so a hook must not carry the source's.
    _out->value_offset = 0u;

    // the slot, when asked for
    if (_out_bytes != NULL)
    {
        *_out_bytes = d_option_slot_const(_from,
                                          _from_values);
    }

    return D_OPTION_KEEP;
}

/**
 * @brief The on_both hook that keeps the delta's cell.
 *
 * @param[in]  _base          the base's cell; unused.
 * @param[in]  _base_values   the base's value block; unused.
 * @param[in]  _delta         the delta's cell.
 * @param[in]  _delta_values  the delta's value block.
 * @param[out] _out           the cell the output receives.
 * @param[out] _out_bytes     where the elected value's bytes are; may be null.
 * @param[in]  _context       unused.
 * @return D_OPTION_KEEP.
 */
static
int32_t
d_internal_take_delta(
    const struct dj_option* _base,
    const unsigned char*    _base_values,
    const struct dj_option* _delta,
    const unsigned char*    _delta_values,
    struct dj_option*       _out,
    const void**            _out_bytes,
    void*                   _context
)
{
    (void)_base; (void)_base_values; (void)_context;

    return d_internal_elect(_delta,
                            _delta_values,
                            _out,
                            _out_bytes);
}

/**
 * @brief The on_both hook that keeps the base's cell.
 *
 * @param[in]  _base          the base's cell.
 * @param[in]  _base_values   the base's value block.
 * @param[in]  _delta         the delta's cell; unused.
 * @param[in]  _delta_values  the delta's value block; unused.
 * @param[out] _out           the cell the output receives.
 * @param[out] _out_bytes     where the elected value's bytes are; may be null.
 * @param[in]  _context       unused.
 * @return D_OPTION_KEEP.
 */
static
int32_t
d_internal_take_base(
    const struct dj_option* _base,
    const unsigned char*    _base_values,
    const struct dj_option* _delta,
    const unsigned char*    _delta_values,
    struct dj_option*       _out,
    const void**            _out_bytes,
    void*                   _context
)
{
    (void)_delta; (void)_delta_values; (void)_context;

    return d_internal_elect(_base,
                            _base_values,
                            _out,
                            _out_bytes);
}

/**
 * @brief The one-sided hook that keeps the cell.
 *
 * @param[in]  _option     the cell only one side holds.
 * @param[in]  _values     that side's value block.
 * @param[out] _out        the cell the output receives.
 * @param[out] _out_bytes  where the elected value's bytes are; may be null.
 * @param[in]  _context    unused.
 * @return D_OPTION_KEEP.
 */
static
int32_t
d_internal_keep_single(
    const struct dj_option* _option,
    const unsigned char*    _values,
    struct dj_option*       _out,
    const void**            _out_bytes,
    void*                   _context
)
{
    (void)_context;

    return d_internal_elect(_option,
                            _values,
                            _out,
                            _out_bytes);
}

/**
 * @brief The one-sided hook that leaves the cell out.
 *
 * @param[in]  _option     the cell; unused.
 * @param[in]  _values     its value block; unused.
 * @param[out] _out        unused.
 * @param[out] _out_bytes  unused.
 * @param[in]  _context    unused.
 * @return D_OPTION_DROP.
 */
static
int32_t
d_internal_drop_single(
    const struct dj_option* _option,
    const unsigned char*    _values,
    struct dj_option*       _out,
    const void**            _out_bytes,
    void*                   _context
)
{
    (void)_option; (void)_values; (void)_out; (void)_out_bytes; (void)_context;

    return D_OPTION_DROP;
}

/**
 * @brief The one-sided hook that refuses the cell: strict's answer to an
 *        extension.
 *
 * @param[in]  _option     the cell; unused.
 * @param[in]  _values     its value block; unused.
 * @param[out] _out        unused.
 * @param[out] _out_bytes  unused.
 * @param[in]  _context    unused.
 * @return -D_OPTION_STATUS_POLICY_REJECTED.
 *
 * C++'s DStrictSubset fires a static_assert here. C reports a formal status,
 * so a caller inspecting the range learns the merge was ill-formed rather than
 * under-provisioned: the same invariant, enforced a tier later.
 */
static
int32_t
d_internal_reject_single(
    const struct dj_option* _option,
    const unsigned char*    _values,
    struct dj_option*       _out,
    const void**            _out_bytes,
    void*                   _context
)
{
    (void)_option; (void)_values; (void)_out; (void)_out_bytes; (void)_context;

    //   C++ `DStrictSubset` fires a static_assert here. C reports a FORMAL
    // status, so a caller inspecting the range learns the merge was ill-formed
    // rather than under-provisioned. Same invariant, different enforcement
    // tier - goal 2 permits exactly this.
    return -((int32_t)D_OPTION_STATUS_POLICY_REJECTED);
}


//==============================================================================
// 2.  THE NAMED POLICIES
//==============================================================================

/*
d_option_policy_is_valid
  A policy with no hook at all drops everything, which is almost certainly a
mistake rather than an intention, so it is refused here rather than silently
returning the empty set.
*/
bool
d_option_policy_is_valid(
    const struct dj_option_policy* _policy
)
{
    // no policy is not valid
    if (_policy == NULL)
    {
        return false;
    }

    //   an all-NULL policy drops everything, which is almost certainly a
    // mistake rather than an intention, so it is rejected here rather than
    // silently returning the empty set.
    return ( (_policy->on_both       != NULL)  ||
             (_policy->on_base_only  != NULL)  ||
             (_policy->on_delta_only != NULL) );
}

/*
d_option_policy_replace
  The delta wins at a shared key; each side's own keys are kept.
*/
struct dj_option_policy
d_option_policy_replace(void)
{
    struct dj_option_policy policy = { 0 };

    policy.on_both       = &d_internal_take_delta;
    policy.on_base_only  = &d_internal_keep_single;
    policy.on_delta_only = &d_internal_keep_single;
    policy.context       = NULL;

    return policy;
}

/*
d_option_policy_keep
  The base wins at a shared key; each side's own keys are kept.
*/
struct dj_option_policy
d_option_policy_keep(void)
{
    struct dj_option_policy policy = { 0 };

    policy.on_both       = &d_internal_take_base;
    policy.on_base_only  = &d_internal_keep_single;
    policy.on_delta_only = &d_internal_keep_single;
    policy.context       = NULL;

    return policy;
}

/*
d_option_policy_subset
  The delta wins at a shared key; its extensions are dropped, so the output's
keys are the base's.
*/
struct dj_option_policy
d_option_policy_subset(void)
{
    struct dj_option_policy policy = { 0 };

    policy.on_both       = &d_internal_take_delta;
    policy.on_base_only  = &d_internal_keep_single;
    policy.on_delta_only = &d_internal_drop_single;
    policy.context       = NULL;

    return policy;
}

/*
d_option_policy_strict
  The delta wins at a shared key; an extension is refused, as the C++ face's
DStrictSubset refuses it at compile time.
*/
struct dj_option_policy
d_option_policy_strict(void)
{
    struct dj_option_policy policy = { 0 };

    policy.on_both       = &d_internal_take_delta;
    policy.on_base_only  = &d_internal_keep_single;
    policy.on_delta_only = &d_internal_reject_single;
    policy.context       = NULL;

    return policy;
}

/*
d_option_policy_filter
  The delta wins at a shared key; the base's own keys are dropped, so the
output's keys are the delta's.
*/
struct dj_option_policy
d_option_policy_filter(void)
{
    struct dj_option_policy policy = { 0 };

    policy.on_both       = &d_internal_take_delta;
    policy.on_base_only  = &d_internal_drop_single;
    policy.on_delta_only = &d_internal_keep_single;
    policy.context       = NULL;

    return policy;
}

/*
d_option_merge_mode_policy
  OVERWRITE selects replace and every other mode keep. ADD_NEW_ONLY and
KEEP_EXISTING share a value, so they cannot disagree about being one mode.
*/
struct dj_option_policy
d_option_merge_mode_policy(
    int32_t _mode
)
{
    // overwrite takes the delta's value
    if (_mode == D_OPTION_MERGE_OVERWRITE)
    {
        return d_option_policy_replace();
    }

    //   ADD_NEW_ONLY and KEEP_EXISTING share a value, so they cannot disagree
    // about being the same mode.
    return d_option_policy_keep();
}


//==============================================================================
// 3.  THE ALGEBRAIC LAWS
//==============================================================================

/*
d_option_set_is_identity
  The monoid identity is the empty set: named rather than open-coded as a count
of 0, so the identity law is asserted against the document's notion, not an
implementation fact that happens to coincide.
*/
bool
d_option_set_is_identity(
    const struct dj_option_set* _set
)
{
    //   the monoid identity is the EMPTY SET. Named rather than open-coded as
    // `count == 0` so the identity law is asserted against the document's
    // notion and not against an implementation fact that happens to coincide.
    return d_option_set_empty(_set);
}

/*
d_option_set_commutes
  body-options.tex: A (+) B equals B (+) A if and only if A ~ B. So this is the
agreement test, not two folds compared - the proposition says the two questions
are one.
*/
bool
d_option_set_commutes(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
)
{
    //   body-options.tex: A (+) B == B (+) A if and only if A ~ B. Implemented
    // AS the agreement test rather than by computing both folds and comparing
    // them: the proposition says the two questions are the same question, so
    // answering it twice would create the possibility of two answers.
    return d_option_set_agrees(_lhs,
                               _rhs,
                               _project,
                               _compare,
                               _context);
}


//==============================================================================
// 4.  THE ENGINE
//==============================================================================

//   d_internal_emit: run one verdict into the output set. The cell says what
// to add; the borrowed pointer says where its bytes are.
/**
 * @brief Applies a hook's verdict: an error stops the merge, a drop adds
 *        nothing, a keep adds the cell and its value.
 *
 * @param[in,out] _out      the output set.
 * @param[in]     _verdict  the hook's verdict.
 * @param[in]     _cell     the cell the hook elected.
 * @param[in]     _bytes    its value's bytes; null for a unary cell.
 * @return a success for a drop or a keep, the error's status for an error
 *         verdict, or the add's failure.
 */
static
struct dj_option_result
d_internal_emit(
    struct dj_option_set*   _out,
    int32_t                 _verdict,
    const struct dj_option* _cell,
    const void*             _bytes
)
{
    // an error verdict fails the override
    if (D_OPTION_VERDICT_IS_ERROR(_verdict))
    {
        return d_option_fail(D_OPTION_VERDICT_STATUS(_verdict));
    }

    // a drop writes nothing
    if (_verdict == D_OPTION_DROP)
    {
        return d_option_ok(0u);
    }

    return d_option_set_add_cell(_out,
                                 _cell,
                                 _bytes);
}

/**
 * @brief The verdict of the hook a base key goes to: on_both for a key the
 *        delta shares, on_base_only for the base's own.
 *
 * @param[in]  _base    the base set.
 * @param[in]  _i       the base cell's index.
 * @param[in]  _delta   the delta set.
 * @param[in]  _policy  the policy.
 * @param[out] _out     the cell the hook elects.
 * @param[out] _bytes   its value's bytes.
 * @return the hook's verdict; D_OPTION_DROP where the policy has no hook,
 *         as a null hook means.
 */
static
int32_t
d_internal_on_base(
    const struct dj_option_set*    _base,
    uint32_t                       _i,
    const struct dj_option_set*    _delta,
    const struct dj_option_policy* _policy,
    struct dj_option*              _out,
    const void**                   _bytes
)
{
    uint32_t j = 0u;

    // a key the delta shares
    if (d_option_set_find(_delta,
                          _base->options[_i].key,
                          &j))
    {
        return (_policy->on_both == NULL)
                   ? D_OPTION_DROP
                   : _policy->on_both(&_base->options[_i],
                                      _base->values,
                                      &_delta->options[j],
                                      _delta->values,
                                      _out,
                                      _bytes,
                                      _policy->context);
    }

    return (_policy->on_base_only == NULL)
               ? D_OPTION_DROP
               : _policy->on_base_only(&_base->options[_i],
                                       _base->values,
                                       _out,
                                       _bytes,
                                       _policy->context);
}

/*
d_option_set_override
  Two passes: every key the base has, through on_both or on_base_only; then the
delta's extensions, through on_delta_only. Aliasing is refused rather than
diagnosed later: an in-place merge would have the walk reading cells it has
already rewritten.
*/
struct dj_option_result
d_option_set_override(
    struct dj_option_set*          _out,
    const struct dj_option_set*    _base,
    const struct dj_option_set*    _delta,
    const struct dj_option_policy* _policy
)
{
    struct dj_option scratch = { 0 };

    // the output and both sets are needed
    if ( (_out == NULL)   ||
         (_base == NULL)  ||
         (_delta == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    //   aliasing is rejected rather than diagnosed later: an in-place merge
    // would have the walk reading cells it has already rewritten.
    if ( (_out == _base) ||
         (_out == _delta) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a policy must be valid
    if (!d_option_policy_is_valid(_policy))
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    d_option_set_clear(_out);

    //   pass one: every key the base has.
    for (uint32_t i = 0u; i < _base->count; ++i)
    {
        const void*   bytes   = NULL;
        const int32_t verdict = d_internal_on_base(_base,
                                                   i,
                                                   _delta,
                                                   _policy,
                                                   &scratch,
                                                   &bytes);

        struct dj_option_result written = d_internal_emit(_out,
                                                          verdict,
                                                          &scratch,
                                                          bytes);

        // a key that would not write fails the override
        if (!written.is_ok)
        {
            return written;
        }
    }

    //   pass two: extensions - keys the delta has and the base does not.
    // Reached only for keys that genuinely are extensions, which is where the
    // C++ engine needs its SFINAE laziness wrapper and C needs nothing.
    for (uint32_t i = 0u; i < _delta->count; ++i)
    {
        // keys the base holds were handled above
        if (d_option_set_contains(_base,
                                  _delta->options[i].key))
        {
            continue;
        }

        // a policy with no rule for delta-only keys drops them
        if (_policy->on_delta_only == NULL)
        {
            continue;
        }

        const void* bytes = NULL;
        int32_t verdict = _policy->on_delta_only(&_delta->options[i],
                                                 _delta->values,
                                                 &scratch,
                                                 &bytes,
                                                 _policy->context);

        struct dj_option_result written = d_internal_emit(_out,
                                                          verdict,
                                                          &scratch,
                                                          bytes);

        // a key that would not write fails the override
        if (!written.is_ok)
        {
            return written;
        }
    }

    return d_option_ok(_out->count);
}

/**
 * @brief Puts another option in a cell's place, as d_option_set_add_cell would
 *        have added it.
 *
 * @param[in,out] _set    the set.
 * @param[in]     _index  the cell's place, which it keeps.
 * @param[in]     _cell   the option that takes it, of the same key.
 * @param[in]     _bytes  its value's bytes; null for one without.
 * @return the option's width, or VALUE_CAPACITY.
 *
 * The slot is used again where the new value fits it. Where it doesn't, the
 * value goes past the last one, and the old bytes stay in the block until
 * d_option_set_compact reclaims them, as a removed cell's do.
 */
static
struct dj_option_result
d_internal_replace_cell(
    struct dj_option_set*   _set,
    uint32_t                _index,
    const struct dj_option* _cell,
    const void*             _bytes
)
{
    struct dj_option* const cell   = &_set->options[_index];
    const uint32_t          size   = _cell->value_size;
    uint32_t                offset = cell->value_offset;

    // a key alone has no slot
    if (d_option_is_unary(_cell))
    {
        *cell = d_option_make_unary(_cell->key,
                                    _cell->key_type);

        return d_option_ok(0u);
    }

    // the alignment d_option_set_add_cell gives a cell of this width
    const uint32_t align = (size == 0u)
                               ? 1u
                               : ((size > 8u) ? 8u : size);

    // a slot that isn't there, is too small or stands wrongly won't do
    if ( (d_option_is_unary(cell))  ||
         (cell->value_size < size)  ||
         ((offset % align) != 0u) )
    {
        offset = (((_set->value_used + align) - 1u) / align) * align;

        if (((uint64_t)offset + (uint64_t)size) >
            (uint64_t)_set->value_capacity)
        {
            return d_option_fail((int32_t)D_OPTION_STATUS_VALUE_CAPACITY);
        }

        _set->value_used = (offset + size);
    }

    *cell = d_option_make(_cell->key,
                          _cell->key_type,
                          _cell->value_type,
                          offset,
                          size,
                          D_OPTION_FLAG_NONE);

    // no value yet: the slot reads as zeroes
    if (_bytes == NULL)
    {
        if (size > 0u)
        {
            memset(_set->values + offset,
                   0,
                   (size_t)size);
        }

        return d_option_ok(size);
    }

    return d_option_write(cell,
                          _set->values,
                          _bytes,
                          (size_t)size);
}

/*
d_option_set_merge
  The in-place shape of the same engine: KEEP_EXISTING leaves a present key
alone, OVERWRITE puts the delta's option in its place, and in every mode a new
key is inserted.
*/
struct dj_option_result
d_option_set_merge(
    struct dj_option_set*       _target,
    const struct dj_option_set* _delta,
    int32_t                     _mode
)
{
    uint32_t j = 0u;

    // a target and a delta, not the same set, are needed
    if ( (_target == NULL)  ||
         (_delta == NULL)   ||
         (_target == _delta) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    uint32_t touched = 0u;

    // each delta key into the target, by the mode
    for (uint32_t i = 0u; i < _delta->count; ++i)
    {
        const struct dj_option* incoming = &_delta->options[i];

        if (d_option_set_find(_target,
                              incoming->key,
                              &j))
        {
            //   KEEP_EXISTING leaves a present key alone; OVERWRITE takes the
            // delta's option, whatever the two carry.
            if (_mode != D_OPTION_MERGE_OVERWRITE)
            {
                continue;
            }

            struct dj_option_result replaced =
                d_internal_replace_cell(_target,
                                        j,
                                        incoming,
                                        d_option_slot_const(incoming,
                                                            _delta->values));

            if (!replaced.is_ok)
            {
                return replaced;
            }

            ++touched;
        }
        else
        {
            //   in EVERY mode a new key is inserted, which is what makes this
            // the in-place shape of the same engine rather than a variant of
            // it.
            struct dj_option_result added =
                d_option_set_add_cell(_target,
                                      incoming,
                                      d_option_slot_const(incoming,
                                                          _delta->values));

            if (!added.is_ok)
            {
                return added;
            }

            ++touched;
        }
    }

    return d_option_ok(touched);
}

/*
d_option_set_compose
  Composition is repeated override, a left fold, well defined because (+) is
associative (the header's section V). Each step's output is the next step's
base, the two sets taking turns, so the fold needs one scratch set and no
allocation.
*/
struct dj_option_result
d_option_set_compose(
    struct dj_option_set*          _out,
    struct dj_option_set*          _scratch,
    const struct dj_option_set*    _base,
    const struct dj_option_set**   _deltas,
    uint32_t                       _count,
    const struct dj_option_policy* _policy
)
{
    // the output, scratch and base are all needed
    if ( (_out == NULL)      ||
         (_scratch == NULL)  ||
         (_base == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // deltas counted must be given
    if ( (_count > 0u) &&
         (_deltas == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    //   composition is repeated OVERRIDE - a left fold, which is well defined
    // precisely because (+) is associative (see the header, section V). This
    // is a loop and not a second engine.
    struct dj_option_set* target = _out;
    struct dj_option_set* spare = _scratch;

    {
        struct dj_option_result seeded = d_option_set_override(target,
                                                               _base,
                                                               _base,
                                                               _policy);

        if (!seeded.is_ok)
        {
            return seeded;
        }
    }

    // apply each delta in turn
    for (uint32_t i = 0u; i < _count; ++i)
    {
        // a missing delta is skipped
        if (_deltas[i] == NULL)
        {
            continue;
        }

        struct dj_option_result stepped = d_option_set_override(spare,
                                                                target,
                                                                _deltas[i],
                                                                _policy);

        if (!stepped.is_ok)
        {
            return stepped;
        }

        //   each step's output is the next step's base, so the two sets swap
        // rather than one being copied into the other.
        struct dj_option_set* swap = target;
        target = spare;
        spare  = swap;
    }

    //   the fold may have finished in the scratch set; the caller asked for
    // the answer in _out, so copy it back only when it is not already there.
    if (target != _out)
    {
        struct dj_option_result copied = d_option_set_override(_out,
                                                               target,
                                                               target,
                                                               _policy);

        if (!copied.is_ok)
        {
            return copied;
        }
    }

    return d_option_ok(_out->count);
}
