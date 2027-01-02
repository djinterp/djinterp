/*******************************************************************************
* djinterp [parse]                                                     machine.c
*
*   Definitions for the non-inline declarations in machine.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/machine.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/machine.h"  // corresponding header
// std
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"                // d_ckd_mul
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#if (D_INTERNAL_PARSE_OP_SET_HEAP == 1)
#include <stdlib.h>  // malloc, free
#endif  // D_INTERNAL_PARSE_OP_SET_HEAP


/*
d_parse_machine_fail
  This is the only way a family should stop on an error. The machine carries no
message field of its own: the reason belongs in the shared diagnostic channel,
where every other stage's findings already are, in order.
*/
void
d_parse_machine_fail(
    struct dj_parse_machine* _machine,
    uint16_t                 _domain,
    uint16_t                 _code,
    struct dj_parse_span     _span,
    const char*              _message
)
{
    if (!_machine)
    {
        return;
    }

    d_parse_machine_halt(_machine,
                         0);

    // a machine with no sink still halts; it just reports nothing
    if (_machine->diag)
    {
        (void)d_parse_diag_emit(_machine->diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                _domain,
                                _code,
                                _span,
                                _message);
    }

    return;
}

/*
d_parse_machine_fail_core
  As d_parse_machine_fail, in the core table's words rather than the caller's.
*/
void
d_parse_machine_fail_core(
    struct dj_parse_machine*         _machine,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count
)
{
    // nothing to halt
    if (!_machine)
    {
        return;
    }

    d_parse_machine_halt(_machine,
                         0);

    // a machine with no sink still halts; the sink's own check covers it
    (void)d_parse_diag_emit_core(_machine->diag,
                                 (int)D_PARSE_SEVERITY_ERROR,
                                 (uint16_t)D_PARSE_DIAG_DOMAIN_MACHINE,
                                 _code,
                                 _span,
                                 _facts,
                                 _fact_count);

    return;
}

/*
d_parse_op_set_init
  The table must be zeroed or the registry cannot tell a hole from a handler;
this zeroes it.
*/
void
d_parse_op_set_init(
    struct dj_parse_op_set* _set,
    uint16_t                _family,
    struct dj_parse_op*     _ops,
    uint32_t                _capacity
)
{
    if (!_set)
    {
        return;
    }

    memset(_set,
           0,
           sizeof(*_set));

    _set->ops      = _ops;
    _set->capacity = (_ops != NULL) ? _capacity : 0u;
    _set->family   = _family;

    // clear the table, so every slot reads as a hole until it is defined
    if ( (_ops != NULL) &&
         (_capacity > 0u) )
    {
        memset(_ops,
               0,
               (size_t)_capacity * sizeof(*_ops));
    }

    return;
}

#if (D_INTERNAL_PARSE_OP_SET_HEAP == 1)

/*
d_parse_op_set_init_heap
  The capacity is a starting point, not a cap: defining an opcode beyond it
grows the table.
*/
int
d_parse_op_set_init_heap(
    struct dj_parse_op_set* _set,
    uint16_t                _family,
    uint32_t                _capacity
)
{
    if (!_set)
    {
        return -1;
    }

    d_parse_op_set_init(_set,
                        _family,
                        NULL,
                        0u);

    // an empty reservation is valid; the first def will allocate
    if (_capacity == 0u)
    {
        _set->flags = (uint8_t)D_PARSE_OP_SET_OWNS_OPS;

        return 0;
    }

    size_t table_bytes = 0u;

    // refuse a size that does not fit in a size_t
    if (d_ckd_mul(&table_bytes,
                  (size_t)_capacity,
                  sizeof(struct dj_parse_op)))
    {
        return -1;
    }

    struct dj_parse_op* table = (struct dj_parse_op*)malloc(table_bytes);

    // check if memory allocation was successful
    if (!table)
    {
        return -1;
    }

    memset(table,
           0,
           table_bytes);

    _set->ops      = table;
    _set->capacity = _capacity;
    _set->flags    = (uint8_t)D_PARSE_OP_SET_OWNS_OPS;

    return 0;
}

/**
 * @brief Grows an owned table to hold at least one more opcode.
 *
 * @param[in,out] _set       the registry to grow.
 * @param[in]     _required  the number of slots the table must hold afterwards.
 * @return 0 on success; -1 if the registry does not own its table or the
 *         reallocation was refused.
 *
 * The shared policy zeroes what it adds, which is what keeps an undefined
 * opcode reading as a hole rather than as whatever the allocator returned.
 */
static int
d_internal_grow(
    struct dj_parse_op_set* _set,
    uint32_t                _required
)
{
    void* const grown = d_parse_grow(_set->ops,
                                     &_set->capacity,
                                     _required,
                                     (uint32_t)sizeof(*_set->ops),
                                     (_set->flags &
                                      D_PARSE_OP_SET_OWNS_OPS) != 0u);

    // check if memory allocation was successful
    if (!grown)
    {
        return -1;
    }

    _set->ops = (struct dj_parse_op*)grown;

    return 0;
}

#else

/**
 * @brief Refuses to grow the table: without the registry's heap, a registry
 *        holds what its caller's table holds.
 *
 * @param[in] _set       the registry.
 * @param[in] _required  the number of slots the table would have to hold.
 * @return -1.
 */
static int
d_internal_grow(
    struct dj_parse_op_set* _set,
    uint32_t                _required
)
{
    (void)_set;
    (void)_required;

    return -1;
}

#endif  // D_INTERNAL_PARSE_OP_SET_HEAP

/*
d_parse_op_set_release
  Frees the table only under D_PARSE_OP_SET_OWNS_OPS, then zeroes the struct.
*/
void
d_parse_op_set_release(
    struct dj_parse_op_set* _set
)
{
    if (!_set)
    {
        return;
    }

#if (D_INTERNAL_PARSE_OP_SET_HEAP == 1)
    // free only what this registry allocated; caller storage is never touched
    if ( (_set->ops != NULL) &&
         ((_set->flags & D_PARSE_OP_SET_OWNS_OPS) != 0u) )
    {
        free(_set->ops);
    }
#endif  // D_INTERNAL_PARSE_OP_SET_HEAP

    memset(_set,
           0,
           sizeof(*_set));

    return;
}

/*
d_parse_op_set_def
  Redefining an opcode replaces it rather than failing, which is what lets a
family layer an instrumented or specialised handler over a base registry without
rebuilding it.
*/
int
d_parse_op_set_def(
    struct dj_parse_op_set* _set,
    int                     _code,
    const char*             _name,
    dj_parse_voperator      _fn,
    void*                   _ctx
)
{
    // reject a missing registry, a negative opcode, or an absent operator
    if ( (!_set)      ||
         (_code < 0)  ||
         (!_fn)       )
    {
        return -1;
    }

    const uint32_t slot = (uint32_t)_code;

    // grow, or refuse, when the opcode lies past the table
    if (slot >= _set->capacity)
    {
        // a build without the registry's heap refuses here
        if (d_internal_grow(_set,
                            slot + 1u) != 0)
        {
            return -1;
        }
    }

    _set->ops[slot].fn   = _fn;
    _set->ops[slot].ctx  = _ctx;
    _set->ops[slot].name = _name;

    // count is one past the highest opcode ever defined, which bounds a find
    if (slot >= _set->count)
    {
        _set->count = slot + 1u;
    }

    return 0;
}

/*
d_parse_op_set_covers
  This is the gate that keeps a second reading of one opcode space honest. A
family that grows an opcode and teaches only its interpreter about it fails this
check against its other backends, which turns a silent loss of coverage into a
test failure.
*/
int
d_parse_op_set_covers(
    const struct dj_parse_op_set* _set,
    const struct dj_parse_op_set* _reference,
    int*                          _missing
)
{
    // report "nothing missing" before any early return, so the out-parameter
    // is never left holding a stale opcode
    if (_missing)
    {
        *_missing = -1;
    }

    // an empty reference is covered by anything, including a missing registry
    if ( (!_reference)       ||
         (!_reference->ops)  ||
         (_reference->count == 0u) )
    {
        return 1;
    }

    // walk the reference's opcodes in order, so the first gap is the lowest
    for (uint32_t code = 0u; code < _reference->count; code++)
    {
        if (!_reference->ops[code].fn)
        {
            continue;
        }

        if (!d_parse_op_set_find(_set,
                                 (int)code))
        {
            if (_missing)
            {
                *_missing = (int)code;
            }

            return 0;
        }
    }

    return 1;
}
