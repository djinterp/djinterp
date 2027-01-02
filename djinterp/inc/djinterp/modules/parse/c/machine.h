/*******************************************************************************
* djinterp [parse]                                                     machine.h
*
* The operator-agnostic execution substrate.
*   A machine is run-state with no opinion about what is being run: a step
* budget, a halt/result pair, a diagnostic channel, and `ext`, an opaque
* pointer a driver aims at its family's private state for the duration of a
* run. An op_set maps an opcode to the operator that implements it. A driver
* fetches, looks up, and calls. There is no switch on opcode anywhere in this
* file, and adding capability to a family means adding a handler, never
* editing a dispatch loop.
*
*   WHAT IS DELIBERATELY ABSENT. The substrate holds no input cursor and names
* no element type. It formerly carried `const char* input` and an `sp`, which
* silently made every family a byte-at-a-time recogniser over one contiguous
* string. A family that reads tokens, or one that reads nothing at all and
* only emits - a generator - paid for a cursor it could not use, and a driver
* over a token stream had nowhere to put its own. Both now live behind `ext`,
* where every other piece of family-private state already lived.
*
*   WHY A TABLE AND NOT A LOOKUP. An opcode space is family-private and dense
* from zero by construction, so the registry is an array indexed by opcode and
* a find is a bounds check plus a load. meta/lookup.h is the right module for
* records whose keys are sparse or opaque; an opcode is neither.
*
*   Requires: c/djinterp.h (qualifier kit), config/parse/cfg_parse.h, and
*             parse/c/diagnostic.h (the channel a halted run reports through).
*
* HOW TO USE
* ----------
*   Define a family's operators in an op_set (d_parse_op_set_init, then
* d_parse_op_set_def for each opcode), initialize a machine with
* d_parse_machine_init, and drive it: fetch an instruction, then
* d_parse_op_set_dispatch, until d_parse_machine_step says the run is over.
*
* OPTIONS
* -------
*   A run's step budget, the machine's step_limit, which a driver may assign
* after d_parse_machine_init; 0 lifts it.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_OP_SET_HEAP compiles d_parse_op_set_init_heap;
* D_CFG_PARSE_MACHINE_TRACE compiles the trace; D_PARSE_MACHINE_STEP_LIMIT is
* the budget a machine starts with (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/machine.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MACHINE
    -----------
    1.  Tracing
         1.  dj_parse_trace_hook
    2.  Run-state
         1.  dj_parse_machine
    3.  Run control
         1.  d_parse_machine_init
         2.  d_parse_machine_halt
         3.  d_parse_machine_step
         4.  d_parse_machine_fail
         5.  d_parse_machine_fail_core
2.  THE OPERATOR REGISTRY
    ---------------------
    1.  The operator
         1.  dj_parse_voperator
         2.  dj_parse_op
    2.  The registry
         1.  dj_parse_op_set
         2.  Registry flags
              1.  D_PARSE_OP_SET_OWNS_OPS
    3.  Registry lifetime
    4.  Registration and dispatch
    5.  Coverage
*/

#ifndef DJINTERP_C_PARSE_MACHINE_H
#define DJINTERP_C_PARSE_MACHINE_H 1

// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_* knobs
#include "./diagnostic.h"           // the channel a halted run reports through,
                                    // and dj_parse_span
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t,
                                                   // uint8_t


//==============================================================================
// 1.  THE MACHINE
//==============================================================================

// 1.1    Tracing
//------------------------------------------------------------------------------
// dj_parse_machine (forward)
//   struct: declared ahead of the hook so the tag the hook names is the file's
// tag and not one scoped to that prototype.
struct dj_parse_machine;

// 1.1.1
// dj_parse_trace_hook
//   type: called once per dispatched operator when tracing is compiled in,
// with the opcode about to run and the name the registry holds for it. Present
// only when D_INTERNAL_PARSE_MACHINE_TRACE is 1.
typedef void (*dj_parse_trace_hook)(void*                          _ctx,
                                    const struct dj_parse_machine* _machine,
                                    int                            _code,
                                    const char*                    _name);

// 1.2    Run-state
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_machine
//   struct: the shared run-state. Public-payload layout - the substrate IS
// the protocol the operators manipulate - so these members are unprefixed and
// written directly by handlers.
//   `ok` is meaningful only once `halted` is set. `step_limit` of 0 disables
// the runaway guard. `diag` may be NULL, in which case a halted run reports
// nothing and the caller learns only `ok`.
//   NOTE: D_INTERNAL_PARSE_MACHINE_TRACE changes this layout, so it must hold
// the same value in every translation unit that touches a machine.
struct dj_parse_machine
{
    long                       steps;
    long                       step_limit;
    int                        halted;
    int                        ok;
    void*                      ext;
    struct dj_parse_diag_sink* diag;
#if (D_INTERNAL_PARSE_MACHINE_TRACE == 1)
    dj_parse_trace_hook trace;
    void*               trace_ctx;
#endif  // D_INTERNAL_PARSE_MACHINE_TRACE
};

// 1.3    Run control
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

// 1.3.1
/**
 * @brief Initialises a machine to a fresh, un-halted run against a diagnostic
 *        sink.
 *
 * @note The step budget starts at D_PARSE_MACHINE_STEP_LIMIT; a driver that
 *       wants a different guard assigns step_limit after this call.
 *
 * @param[in,out] _machine  the machine to initialise; ignored if NULL.
 * @param[in,out] _diag     the sink a halted run reports through; may be NULL.
 */
D_INLINE
void
d_parse_machine_init(
    struct dj_parse_machine*   _machine,
    struct dj_parse_diag_sink* _diag
)
{
    if (!_machine)
    {
        return;
    }

    _machine->steps      = 0L;
    _machine->step_limit = D_PARSE_MACHINE_STEP_LIMIT;
    _machine->halted     = 0;
    _machine->ok         = 0;
    _machine->ext        = NULL;
    _machine->diag       = _diag;
#if (D_INTERNAL_PARSE_MACHINE_TRACE == 1)
    _machine->trace      = NULL;
    _machine->trace_ctx  = NULL;
#endif  // D_INTERNAL_PARSE_MACHINE_TRACE

    return;
}

// 1.3.2
/**
 * @brief Stops the run and records its outcome.
 *
 * @param[in,out] _machine  the machine to halt; ignored if NULL.
 * @param[in]     _ok       non-zero if the run succeeded.
 */
D_INLINE
void
d_parse_machine_halt(
    struct dj_parse_machine* _machine,
    int                      _ok
)
{
    if (!_machine)
    {
        return;
    }

    _machine->halted = 1;
    _machine->ok     = (_ok != 0) ? 1 : 0;

    return;
}

// 1.3.4
/**
 * @brief Halts a run as failed and reports why.
 *
 * @param[in,out] _machine  the machine to halt; ignored if NULL.
 * @param[in]     _domain   the emitting family's diagnostic domain.
 * @param[in]     _code     the condition, in that domain's private code space.
 * @param[in]     _span     where in the subject the failure occurred.
 * @param[in]     _message  human-readable text; may be NULL.
 */
void
d_parse_machine_fail(
    struct dj_parse_machine* _machine,
    uint16_t                 _domain,
    uint16_t                 _code,
    struct dj_parse_span     _span,
    const char*              _message
);

// 1.3.5
/**
 * @brief Halts a run as failed, and reports a core code of the machine's domain
 *        by its row of D_PARSE_CORE_CODES and the facts it is given.
 *
 * @param[in,out] _machine     the machine to halt; ignored if NULL.
 * @param[in]     _code        a dj_parse_diag_code value.
 * @param[in]     _span        where in the subject the failure occurred.
 * @param[in]     _facts       its facts, by the names its row lists; may be
 *                             NULL with 0.
 * @param[in]     _fact_count  how many.
 */
void
d_parse_machine_fail_core(
    struct dj_parse_machine*         _machine,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count
);

// 1.3.3
/**
 * @brief Charges one dispatch against the step budget.
 *
 * @note A driver calls this once per operator, before dispatching. Exceeding
 *       the budget halts the run and reports D_PARSE_DIAG_STEP_LIMIT, so a
 *       family whose program loops forever fails as a diagnosed error rather
 *       than as a hang.
 *
 * @param[in,out] _machine  the machine being run; a NULL machine cannot
 *                          continue.
 * @retval 1  when the run may continue.
 * @retval 0  when it is halted or has just exhausted its budget.
 */
D_INLINE
int
d_parse_machine_step(
    struct dj_parse_machine* _machine
)
{
    // a missing or already-stopped machine dispatches nothing further
    if ( (!_machine) ||
         (_machine->halted) )
    {
        return 0;
    }

    _machine->steps++;

    // check the runaway guard, which a step_limit of 0 disables
    if ( (_machine->step_limit > 0L) &&
         (_machine->steps > _machine->step_limit) )
    {
        const struct dj_parse_diag_fact limit =
            d_parse_diag_fact_signed("limit",
                                     _machine->step_limit);

        d_parse_machine_fail_core(_machine,
                                  (uint16_t)D_PARSE_DIAG_STEP_LIMIT,
                                  d_parse_span_unknown(),
                                  &limit,
                                  1u);

        return 0;
    }

    return 1;
}

D_EXTERN_C_END


//==============================================================================
// 2.  THE OPERATOR REGISTRY
//==============================================================================

// 2.1    The operator
//------------------------------------------------------------------------------
// 2.1.1
// dj_parse_voperator
//   type: a parsing operator - an effect on the machine. A plain function
// pointer plus a context pointer rather than a closure object, so the
// indirection is one call through a known signature, the registry is a POD,
// and a handler written in either language is callable from the other.
typedef void (*dj_parse_voperator)(struct dj_parse_machine* _machine,
                                   void*                    _ctx);

// 2.1.2
// dj_parse_op
//   struct: one registered operator: what to call, what to pass it, and what
// to call it in a trace or a disassembly.
struct dj_parse_op
{
    dj_parse_voperator fn;
    void*              ctx;
    const char*        name;
};

// 2.2    The registry
//------------------------------------------------------------------------------
// 2.2.1
// dj_parse_op_set
//   struct: a family's opcode-to-operator table. `count` is one past the
// highest opcode ever defined, so it bounds a find; entries below it with a
// NULL `fn` are holes and find reports them as absent. A driver dispatches
// only through this table and never names an opcode, which is what keeps the
// machine operator-agnostic and opcode spaces family-private.
//   `family` names WHICH private space, so a program written for one family
// and a registry reading another can be caught rather than merely documented
// - see d_parse_program_verify. Two registries over one opcode space, such as
// an interpreter and a code generator, share a family and differ only in what
// their handlers do.
struct dj_parse_op_set
{
    struct dj_parse_op* ops;
    uint32_t            count;
    uint32_t            capacity;
    uint16_t            family;
    uint8_t             flags;
    uint8_t             reserved;
};

// 2.2.2
// Registry flags

// 2.2.2.1
// D_PARSE_OP_SET_OWNS_OPS
//   constant: the table was allocated by the registry and is freed by
// d_parse_op_set_release.
#define D_PARSE_OP_SET_OWNS_OPS         0x01u

// 2.3    Registry lifetime
//------------------------------------------------------------------------------
/**
 * @brief Initialises a registry over a caller-supplied table.
 *
 * @param[out]    _set       the registry to initialise; ignored if NULL.
 * @param[in]     _family    which private opcode space this registry reads.
 * @param[in,out] _ops       storage for the opcode table; may be NULL for an
 *                           empty registry.
 * @param[in]     _capacity  how many opcodes _ops holds, which caps the opcode
 *                           space.
 */
D_EXTERN_C_BEGIN
void
d_parse_op_set_init(
    struct dj_parse_op_set* _set,
    uint16_t                _family,
    struct dj_parse_op*     _ops,
    uint32_t                _capacity
);

#if (D_INTERNAL_PARSE_OP_SET_HEAP == 1)
/**
 * @brief Initialises a registry over a table it allocates and owns.
 *
 * @param[out] _set       the registry to initialise; ignored if NULL.
 * @param[in]  _family    which private opcode space this registry reads.
 * @param[in]  _capacity  opcodes to reserve room for; 0 reserves nothing and
 *                        defers the first allocation to the first definition.
 * @return 0 on success; -1 if _set is NULL or the allocation was refused.
 */
D_NODISCARD
int
d_parse_op_set_init_heap(
    struct dj_parse_op_set* _set,
    uint16_t                _family,
    uint32_t                _capacity
);
#endif  // D_INTERNAL_PARSE_OP_SET_HEAP

/**
 * @brief Releases any table the registry owns and leaves it empty.
 *
 * @param[in,out] _set  the registry to release; ignored if NULL.
 */
void
d_parse_op_set_release(
    struct dj_parse_op_set* _set
);

// 2.4    Registration and dispatch
//------------------------------------------------------------------------------
/**
 * @brief Registers an operator under an opcode.
 *
 * @param[in,out] _set   the registry to define into; may be NULL.
 * @param[in]     _code  the opcode, in this family's private space; must not be
 *                       negative.
 * @param[in]     _name  display name for traces and disassembly; may be NULL.
 * @param[in]     _fn    the operator to call; must not be NULL.
 * @param[in,out] _ctx   passed to the operator unchanged; may be NULL.
 * @return 0 on success; -1 on an invalid argument, or when the opcode lies
 *         beyond a fixed table that cannot grow.
 */
D_NODISCARD
int
d_parse_op_set_def(
    struct dj_parse_op_set* _set,
    int                     _code,
    const char*             _name,
    dj_parse_voperator      _fn,
    void*                   _ctx
);

/**
 * @brief The operator registered for an opcode.
 *
 * @param[in] _set   the registry to search; may be NULL.
 * @param[in] _code  the opcode, in this family's private space.
 * @return a pointer to the registered operator, or NULL when the opcode is out
 *         of range or is a hole in the table.
 */
D_INLINE
const struct dj_parse_op*
d_parse_op_set_find(
    const struct dj_parse_op_set* _set,
    int                           _code
)
{
    // reject a missing registry, a negative or out-of-range opcode, and a hole
    if ( (!_set)                           ||
         (!_set->ops)                      ||
         (_code < 0)                       ||
         ((uint32_t)_code >= _set->count)  ||
         (!_set->ops[_code].fn)            )
    {
        return NULL;
    }

    return &_set->ops[_code];
}

/**
 * @brief The display name registered for an opcode.
 *
 * @param[in] _set   the registry to search; may be NULL.
 * @param[in] _code  the opcode, in this family's private space.
 * @return the name, or "?" when the opcode is not registered. Never NULL.
 */
D_INLINE
const char*
d_parse_op_set_name(
    const struct dj_parse_op_set* _set,
    int                           _code
)
{
    const struct dj_parse_op* op = d_parse_op_set_find(_set,
                                                       _code);

    if ( (!op) ||
         (!op->name) )
    {
        return "?";
    }

    return op->name;
}

/**
 * @brief Charges a step, then runs the operator registered for an opcode.
 *
 * @note This is the whole of a driver's inner loop besides the fetch. An
 *       unregistered opcode halts the run and reports D_PARSE_DIAG_UNKNOWN_OP
 *       rather than being ignored, because a program holding an opcode its
 *       family does not implement is a generator bug and silence would bury
 *       it.
 *
 * @param[in,out] _machine  the machine to run the operator against; ignored if
 *                          NULL.
 * @param[in]     _set      the family's registry.
 * @param[in]     _code     the opcode to dispatch.
 * @retval 1  when an operator ran and the machine may continue.
 * @retval 0  when the run is halted, out of budget, or the opcode is
 *            unregistered.
 */
D_INLINE
int
d_parse_op_set_dispatch(
    struct dj_parse_machine*      _machine,
    const struct dj_parse_op_set* _set,
    int                           _code
)
{
    if (!d_parse_machine_step(_machine))
    {
        return 0;
    }

    const struct dj_parse_op* op = d_parse_op_set_find(_set,
                                                       _code);

    // an opcode with no handler is a hard error, not a no-op
    if (!op)
    {
        // the step was counted as the dispatch began, so it is at least 1
        const struct dj_parse_diag_fact facts[3] =
        {
            d_parse_diag_fact_signed("op",
                                     (long)_code),
            d_parse_diag_fact_signed("step",
                                     _machine->steps),
            d_parse_diag_fact_flag("known",
                                   1)
        };

        d_parse_machine_fail_core(_machine,
                                  (uint16_t)D_PARSE_DIAG_UNKNOWN_OP,
                                  d_parse_span_unknown(),
                                  facts,
                                  3u);

        return 0;
    }

#if (D_INTERNAL_PARSE_MACHINE_TRACE == 1)
    // report the dispatch before it happens, so a trace shows the step that
    // faulted rather than stopping one short of it
    if (_machine->trace)
    {
        _machine->trace(_machine->trace_ctx,
                        _machine,
                        _code,
                        op->name);
    }
#endif  // D_INTERNAL_PARSE_MACHINE_TRACE

    op->fn(_machine,
           op->ctx);

    return (_machine->halted) ? 0 : 1;
}

// 2.5    Coverage
//------------------------------------------------------------------------------
/**
 * @brief Whether a registry implements every opcode another one defines.
 *
 * @param[in]  _set        the registry under test; may be NULL.
 * @param[in]  _reference  the registry whose opcodes must all be present; may
 *                         be NULL.
 * @param[out] _missing    receives the lowest uncovered opcode, or -1 when
 *                         none; optional.
 * @retval 1  when every opcode defined in _reference is defined in _set.
 * @retval 0  otherwise.
 */
D_NODISCARD
int
d_parse_op_set_covers(
    const struct dj_parse_op_set* _set,
    const struct dj_parse_op_set* _reference,
    int*                          _missing
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_MACHINE_H
