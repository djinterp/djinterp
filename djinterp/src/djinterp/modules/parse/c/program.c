/*******************************************************************************
* djinterp [parse]                                                     program.c
*
*   Definitions for the non-inline declarations in program.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/program.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/program.h"  // corresponding header
// std
#include <stdio.h>   // printf, snprintf
#include <string.h>  // memset, memcpy
// djinterp
#include "../../../../../inc/djinterp/c/dbit.h"                   // d_load_le32
#include "../../../../../inc/djinterp/c/dckdint.h"                // d_ckd_mul
#include "../../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a64_fold
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#if (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)
#include <stdlib.h>  // malloc, free
#endif  // D_INTERNAL_PARSE_PROGRAM_HEAP


// D_INTERNAL_PROGRAM_MAGIC
//   macro: the four bytes a written program begins with, so a read refuses a
// buffer that is not one rather than trusting the counts inside it.
#define D_INTERNAL_PROGRAM_MAGIC    0x4A505247u

// D_INTERNAL_PROGRAM_FORMAT
//   macro: the transport format version. A read refuses anything else; the
// version travels in the header so a future format can be recognised rather
// than mis-parsed.
#define D_INTERNAL_PROGRAM_FORMAT   1u

// D_INTERNAL_PROGRAM_HEADER
//   macro: the fixed part of a written program, in bytes - magic, format,
// family, entry, and the four counts.
#define D_INTERNAL_PROGRAM_HEADER   32u

/*
d_parse_program_init
  The pool is left empty. A family whose operands are all immediates and branch
targets needs nothing more; one with classes or names initialises program.pool
through the pool API, or uses the heap form below, which does both.
*/
void
d_parse_program_init(
    struct dj_parse_program* _program,
    uint16_t                 _family,
    struct dj_parse_instr*   _code,
    uint32_t                 _capacity
)
{
    if (!_program)
    {
        return;
    }

    memset(_program,
           0,
           sizeof(*_program));

    _program->code     = _code;
    _program->capacity = (_code != NULL) ? _capacity : 0u;
    _program->family   = _family;
    _program->format   = (uint16_t)D_INTERNAL_PROGRAM_FORMAT;

    d_parse_pool_init(&_program->pool,
                      NULL,
                      0u,
                      NULL,
                      0u);

    return;
}

#if (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)

/*
d_parse_program_init_heap
  Starts from d_parse_program_init with no storage. A zero capacity takes
D_PARSE_PROGRAM_DEFAULT_CODE, and the pool takes its own defaults. If the pool
cannot be allocated the code array is freed, so failure leaves an empty program.
*/
int
d_parse_program_init_heap(
    struct dj_parse_program* _program,
    uint16_t                 _family,
    uint32_t                 _capacity
)
{
    if (!_program)
    {
        return -1;
    }

    d_parse_program_init(_program,
                         _family,
                         NULL,
                         0u);

    const uint32_t slots = (_capacity > 0u)
                           ? _capacity
                           : (uint32_t)D_PARSE_PROGRAM_DEFAULT_CODE;

    size_t code_bytes = 0u;

    // refuse a size that does not fit in a size_t
    if (d_ckd_mul(&code_bytes,
                  (size_t)slots,
                  sizeof(struct dj_parse_instr)))
    {
        return -1;
    }

    struct dj_parse_instr* code = (struct dj_parse_instr*)malloc(code_bytes);

    // check if memory allocation was successful
    if (!code)
    {
        return -1;
    }

    // check if the pool's storage was obtained
    if (d_parse_pool_init_heap(&_program->pool,
                               0u,
                               0u) != 0)
    {
        free(code);

        return -1;
    }

    _program->code     = code;
    _program->capacity = slots;
    _program->flags    = (uint8_t)D_PARSE_PROGRAM_OWNS_CODE;

    return 0;
}

/**
 * @brief Grows an owned instruction array so one more instruction fits.
 *
 * @param[in,out] _program  the program to grow.
 * @return 0 on success; -1 when the program does not own its code or a
 *         reallocation was refused.
 */
static int
d_internal_grow(
    struct dj_parse_program* _program
)
{
    void* const grown = d_parse_grow(_program->code,
                                     &_program->capacity,
                                     _program->count + 1u,
                                     (uint32_t)sizeof(*_program->code),
                                     (_program->flags &
                                      D_PARSE_PROGRAM_OWNS_CODE) != 0u);

    // check if memory allocation was successful
    if (!grown)
    {
        return -1;
    }

    _program->code = (struct dj_parse_instr*)grown;

    return 0;
}

#else

/**
 * @brief Refuses to grow the instruction array: without the program's heap,
 *        a program holds what its caller's array holds.
 *
 * @param[in] _program  the program.
 * @return -1.
 */
static int
d_internal_grow(
    struct dj_parse_program* _program
)
{
    (void)_program;

    return -1;
}

#endif  // D_INTERNAL_PARSE_PROGRAM_HEAP

/*
d_parse_program_reset
  Zeroes the count and the entry, clears VERIFIED and resets the pool, keeping
the ownership flags and the family.
*/
void
d_parse_program_reset(
    struct dj_parse_program* _program
)
{
    if (!_program)
    {
        return;
    }

    _program->count = 0u;
    _program->entry = 0u;
    _program->flags = (uint8_t)(_program->flags & ~D_PARSE_PROGRAM_VERIFIED);

    d_parse_pool_reset(&_program->pool);

    return;
}

/*
d_parse_program_release
  Frees the code array only under D_PARSE_PROGRAM_OWNS_CODE, releases the pool,
which applies its own ownership flags, then zeroes the struct.
*/
void
d_parse_program_release(
    struct dj_parse_program* _program
)
{
    if (!_program)
    {
        return;
    }

#if (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)
    // free only what this program allocated; caller storage is never touched
    if ( (_program->code != NULL) &&
         ((_program->flags & D_PARSE_PROGRAM_OWNS_CODE) != 0u) )
    {
        free(_program->code);
    }
#endif  // D_INTERNAL_PARSE_PROGRAM_HEAP

    d_parse_pool_release(&_program->pool);

    memset(_program,
           0,
           sizeof(*_program));

    return;
}

/*
d_parse_program_emit
  The returned counter is what a generator patches later, which is why this
returns a position rather than a status: a forward branch is emitted with a
placeholder operand and fixed up once its target is known.
*/
int32_t
d_parse_program_emit(
    struct dj_parse_program* _program,
    int                      _op,
    int32_t                  _a,
    int32_t                  _b
)
{
    // reject a missing program and an opcode outside the field's range
    if ( (!_program)     ||
         (_op < 0)       ||
         (_op > 0xFFFF)  )
    {
        return -1;
    }

    // make room, or refuse
    if (_program->count >= _program->capacity)
    {
        // a build without the program's heap refuses here
        if (d_internal_grow(_program) != 0)
        {
            return -1;
        }
    }

    const uint32_t pc = _program->count;

    _program->code[pc].op    = (uint16_t)_op;
    _program->code[pc].flags = 0u;
    _program->code[pc].a     = _a;
    _program->code[pc].b     = _b;

    _program->count++;

    // any edit invalidates the last verification
    _program->flags = (uint8_t)(_program->flags & ~D_PARSE_PROGRAM_VERIFIED);

    return (int32_t)pc;
}

/*
d_parse_program_patch
  Pass D_PARSE_KEEP for an operand that should not change, so fixing up a
forward branch target does not have to restate the operand beside it.
*/
int
d_parse_program_patch(
    struct dj_parse_program* _program,
    int32_t                  _pc,
    int32_t                  _a,
    int32_t                  _b
)
{
    // reject a missing program and a counter outside the stream
    if ( (!_program)                         ||
         (!_program->code)                   ||
         (_pc < 0)                           ||
         ((uint32_t)_pc >= _program->count)  )
    {
        return -1;
    }

    if (_a != D_PARSE_KEEP)
    {
        _program->code[_pc].a = _a;
    }

    if (_b != D_PARSE_KEEP)
    {
        _program->code[_pc].b = _b;
    }

    // any edit invalidates the last verification
    _program->flags = (uint8_t)(_program->flags & ~D_PARSE_PROGRAM_VERIFIED);

    return 0;
}

/*
d_parse_program_intern_charset
  Interns the bitmap's D_PARSE_CHARSET_BYTES raw bytes, so equal sets share one
pool entry.
*/
uint32_t
d_parse_program_intern_charset(
    struct dj_parse_program*       _program,
    const struct dj_parse_charset* _set
)
{
    if ( (!_program) ||
         (!_set)     )
    {
        return D_PARSE_POOL_NONE;
    }

    return d_parse_pool_intern(&_program->pool,
                               _set->bits,
                               D_PARSE_CHARSET_BYTES);
}

/*
d_parse_program_intern_name
  Interns the name with its terminator, through d_parse_pool_intern_string, so
the pool hands back a C string.
*/
uint32_t
d_parse_program_intern_name(
    struct dj_parse_program* _program,
    const char*              _name
)
{
    if (!_program)
    {
        return D_PARSE_POOL_NONE;
    }

    return d_parse_pool_intern_string(&_program->pool,
                                      _name);
}

/**
 * @brief Reports an error of the program's domain, in its code's own words.
 *
 * @param[in,out] _diag   the sink to report through; may be NULL.
 * @param[in]     _code   a dj_parse_diag_code value.
 * @param[in]     _span   the instructions it is about.
 * @param[in]     _facts  its facts, by the names its row lists; may be NULL
 *                        with 0.
 * @param[in]     _count  how many.
 */
static void
d_internal_program_error(
    struct dj_parse_diag_sink*       _diag,
    int                              _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _count
)
{
    (void)d_parse_diag_emit_core(_diag,
                                 (int)D_PARSE_SEVERITY_ERROR,
                                 (uint16_t)D_PARSE_DIAG_DOMAIN_PROGRAM,
                                 (uint16_t)_code,
                                 _span,
                                 _facts,
                                 _count);

    return;
}

/**
 * @brief Reports an instruction whose opcode no operator stands for.
 *
 * @param[in,out] _diag  the sink to report through; may be NULL.
 * @param[in]     _op    the opcode.
 * @param[in]     _pc    the instruction's counter.
 */
static void
d_internal_program_unknown_op(
    struct dj_parse_diag_sink* _diag,
    uint32_t                   _op,
    uint32_t                   _pc
)
{
    const struct dj_parse_diag_fact facts[3] =
    {
        d_parse_diag_fact_unsigned("op",
                                   (unsigned long)_op),
        d_parse_diag_fact_unsigned("pc",
                                   (unsigned long)_pc),
        d_parse_diag_fact_flag("known",
                               1)
    };

    d_internal_program_error(_diag,
                             (int)D_PARSE_DIAG_UNKNOWN_OP,
                             d_parse_span_make(_pc,
                                               1u),
                             facts,
                             3u);

    return;
}

/**
 * @brief What an operand must name and does not, or NULL where it may stand.
 *
 * @param[in] _program  the program being verified.
 * @param[in] _kind     the declared operand kind.
 * @param[in] _value    the operand as stored.
 * @return the thing's name, for the diagnostic; NULL for an operand that names
 *         it, and for a kind that names nothing in the pool, a target among
 *         them.
 */
static const char*
d_internal_operand_lacks(
    const struct dj_parse_program* _program,
    uint8_t                        _kind,
    int32_t                        _value
)
{
    // a class is its own kind of entry
    if (_kind == D_PARSE_OPERAND_CHARSET)
    {
        return (d_parse_program_charset(_program,
                                        (uint32_t)_value))
               ? NULL
               : "character class";
    }

    // a target is the caller's to check, and the immediate and the unused
    // carry nothing this level can
    if ( (_kind != D_PARSE_OPERAND_NAME) &&
         (_kind != D_PARSE_OPERAND_BLOB) )
    {
        return NULL;
    }

    const uint32_t length = d_parse_pool_length(&_program->pool,
                                                (uint32_t)_value);

    // nothing there
    if (length == 0u)
    {
        return "pool entry";
    }

    // a name is read as a string, so its entry must end as one
    return ( (_kind == D_PARSE_OPERAND_NAME) &&
             (d_parse_pool_string(&_program->pool,
                                  (uint32_t)_value)[length - 1u] != '\0') )
           ? "string"
           : NULL;
}

/**
 * @brief Verifies one operand against the kind its opcode declares.
 *
 * @param[in,out] _program  the program being verified.
 * @param[in]     _kind     the declared operand kind.
 * @param[in]     _value    the operand as stored.
 * @param[in]     _pc       the instruction's counter, for the diagnostic.
 * @param[in]     _which    "a" or "b", for the diagnostic.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @retval 1  when the operand is usable.
 * @retval 0  otherwise.
 */
static int
d_internal_check_operand(
    struct dj_parse_program*   _program,
    uint8_t                    _kind,
    int32_t                    _value,
    int32_t                    _pc,
    const char*                _which,
    struct dj_parse_diag_sink* _diag
)
{
    // a branch must land on an instruction of this program; one past the end
    // is not a target, it is a fall-off
    const bool target = (_kind == D_PARSE_OPERAND_TARGET);
    const bool lands  = ( (_value >= 0) &&
                          ((uint32_t)_value < _program->count) );

    // record the landing site while we are here, so a code generator does not
    // have to re-derive it
    if ( (target) &&
         (lands) )
    {
        _program->code[_value].flags |= (uint16_t)D_PARSE_INSTR_FLAG_TARGET;

        return 1;
    }

    const char* const lacks = d_internal_operand_lacks(_program,
                                                       _kind,
                                                       _value);

    // a usable operand of any other kind
    if ( (!target) &&
         (!lacks) )
    {
        return 1;
    }

    const struct dj_parse_diag_fact facts[4] =
    {
        d_parse_diag_fact_text("operand",
                               _which,
                               1u),
        d_parse_diag_fact_signed("pc",
                                 (long)_pc),
        d_parse_diag_fact_signed((target) ? "target" : "value",
                                 (long)_value),
        d_parse_diag_fact_text("wants",
                               lacks,
                               (lacks) ? (uint32_t)strlen(lacks) : 0u)
    };

    d_internal_program_error(_diag,
                             (target) ? (int)D_PARSE_DIAG_BAD_TARGET
                                      : (int)D_PARSE_DIAG_BAD_OPERAND,
                             d_parse_span_make((uint32_t)_pc,
                                               1u),
                             facts,
                             (target) ? 3u : 4u);

    return 0;
}

/**
 * @brief Checks a program's family against its registry's, and its entry
 *        point, reporting each problem.
 *
 * @param[in]     _program  the program.
 * @param[in]     _ops      the registry that will run it; may be NULL.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @retval true   when both hold.
 * @retval false  when either does not.
 */
static bool
d_internal_verify_header(
    const struct dj_parse_program* _program,
    const struct dj_parse_op_set*  _ops,
    struct dj_parse_diag_sink*     _diag
)
{
    bool ok = true;

    // the opcode space a program is written in must be the one the registry
    // reads; a program run against the wrong family would dispatch real
    // handlers on meaningless opcodes
    if ( (_ops != NULL) &&
         (_ops->family != _program->family) )
    {
        const struct dj_parse_diag_fact facts[3] =
        {
            d_parse_diag_fact_unsigned("family",
                                       (unsigned long)_program->family),
            d_parse_diag_fact_unsigned("reads",
                                       (unsigned long)_ops->family),
            d_parse_diag_fact_flag("known",
                                   1)
        };

        d_internal_program_error(_diag,
                                 (int)D_PARSE_DIAG_FAMILY_MISMATCH,
                                 d_parse_span_unknown(),
                                 facts,
                                 3u);

        ok = false;
    }

    // the entry point must be an instruction, unless the program is empty
    if ( (_program->count > 0u) &&
         (_program->entry >= _program->count) )
    {
        const struct dj_parse_diag_fact entry =
            d_parse_diag_fact_unsigned("entry",
                                       (unsigned long)_program->entry);

        d_internal_program_error(_diag,
                                 (int)D_PARSE_DIAG_BAD_TARGET,
                                 d_parse_span_unknown(),
                                 &entry,
                                 1u);

        ok = false;
    }

    return ok;
}

/**
 * @brief Checks one instruction: its opcode against the registry, and its
 *        operands against the family's shapes, reporting each problem.
 *
 * @param[in,out] _program   the program; a branch's target gains
 *                           D_PARSE_INSTR_FLAG_TARGET.
 * @param[in]     _pc        the instruction's index.
 * @param[in]     _ops       the registry; may be NULL.
 * @param[in]     _shapes    the family's operand kinds; may be NULL.
 * @param[in]     _shapes_n  how many opcodes _shapes describes.
 * @param[in,out] _diag      the sink to report through; may be NULL.
 * @retval true   when the instruction is usable.
 * @retval false  when it is not.
 */
static bool
d_internal_verify_instr(
    struct dj_parse_program*        _program,
    uint32_t                        _pc,
    const struct dj_parse_op_set*   _ops,
    const struct dj_parse_op_shape* _shapes,
    uint32_t                        _shapes_n,
    struct dj_parse_diag_sink*      _diag
)
{
    const struct dj_parse_instr* const instruction = &_program->code[_pc];

    // an opcode the registry has no handler for
    if ( (_ops != NULL) &&
         (!d_parse_op_set_find(_ops,
                               (int)instruction->op)) )
    {
        d_internal_program_unknown_op(_diag,
                                      (uint32_t)instruction->op,
                                      _pc);

        return false;
    }

    // without a shape table this level cannot know what the operands mean,
    // so structure is all it checks
    if ( (!_shapes) ||
         (instruction->op >= _shapes_n) )
    {
        return true;
    }

    const struct dj_parse_op_shape shape = _shapes[instruction->op];

    // both operands, each reported where it is wrong
    const bool a = d_internal_check_operand(_program,
                                            shape.a,
                                            instruction->a,
                                            (int32_t)_pc,
                                            "a",
                                            _diag);
    const bool b = d_internal_check_operand(_program,
                                            shape.b,
                                            instruction->b,
                                            (int32_t)_pc,
                                            "b",
                                            _diag);

    return ( (a) &&
             (b) );
}

/*
d_parse_program_verify
  This is where invariant 2 stops being a convention. A program records the
opcode space it was written in; running it against another family's registry is
the mistake a second family makes possible, and it is caught here rather than by
a wrong parse at run time.
  Verification also annotates: every instruction some branch lands on gets
D_PARSE_INSTR_FLAG_TARGET, which is exactly what a code generator needs and
would otherwise re-derive.
*/
int
d_parse_program_verify(
    struct dj_parse_program*        _program,
    const struct dj_parse_op_set*   _ops,
    const struct dj_parse_op_shape* _shapes,
    uint32_t                        _shapes_n,
    struct dj_parse_diag_sink*      _diag
)
{
    // no program is no usable one
    if (!_program)
    {
        return -1;
    }

    bool ok = d_internal_verify_header(_program,
                                       _ops,
                                       _diag);

    // clear the annotation before re-deriving it, so a target that a patch
    // removed does not keep its flag
    for (uint32_t pc = 0u; pc < _program->count; pc++)
    {
        _program->code[pc].flags = (uint16_t)
            (_program->code[pc].flags & ~D_PARSE_INSTR_FLAG_TARGET);
    }

    // walk every instruction, reporting all its problems rather than the
    // first, because a generator bug usually shows up more than once
    for (uint32_t pc = 0u; pc < _program->count; pc++)
    {
        // each instruction checked, whatever the ones before it showed
        if (!d_internal_verify_instr(_program,
                                     pc,
                                     _ops,
                                     _shapes,
                                     _shapes_n,
                                     _diag))
        {
            ok = false;
        }
    }

    // a program with no problem is marked verified
    if (ok)
    {
        _program->flags |= (uint8_t)D_PARSE_PROGRAM_VERIFIED;
    }

    return ok ? 0 : -1;
}

/*
d_parse_program_hash
  FNV-1a over the fields in a defined order rather than over the memory image,
because the image carries capacity, ownership flags, and padding, none of which
are part of what the program IS. Two programs that mean the same thing digest
the same even when one grew its storage and the other did not. This is a cache
key, not a cryptographic hash.
*/
uint64_t
d_parse_program_hash(
    const struct dj_parse_program* _program
)
{
    // no program digests as the offset basis alone
    if (!_program)
    {
        return D_HASH_FNV1A64_BASIS;
    }

    uint64_t digest = D_HASH_FNV1A64_BASIS;

    digest = d_hash_fnv1a64_fold(digest,
                                 _program->family);
    digest = d_hash_fnv1a64_fold(digest,
                                 _program->entry);
    digest = d_hash_fnv1a64_fold(digest,
                                 _program->count);

    // fold the instructions field by field; the annotation flags are derived
    // and are deliberately left out, so verifying a program does not change
    // its identity
    for (uint32_t pc = 0u; pc < _program->count; pc++)
    {
        const struct dj_parse_instr* const instr = &_program->code[pc];

        digest = d_hash_fnv1a64_fold(digest,
                                     instr->op);
        digest = d_hash_fnv1a64_fold(digest,
                                     (uint32_t)instr->a);
        digest = d_hash_fnv1a64_fold(digest,
                                     (uint32_t)instr->b);
    }

    // the pool's own digest last, folded as one value
    const uint64_t pool = d_parse_pool_hash(&_program->pool);

    digest = d_hash_fnv1a64_fold(digest,
                                 pool);

    return digest;
}

#if (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)

/**
 * @brief Writes a 32-bit value little-endian, if there is room.
 *
 * @param[in,out] _out     the buffer; may be NULL.
 * @param[in]     _size    its size in bytes.
 * @param[in]     _cursor  the offset to write at.
 * @param[in]     _value   the value to write.
 */
static void
d_internal_put32(
    unsigned char* _out,
    size_t         _size,
    size_t         _cursor,
    uint32_t       _value
)
{
    // write only when the whole field fits, so a sizing pass may pass NULL
    if ( (!_out) ||
         ((_cursor + 4u) > _size) )
    {
        return;
    }

    _out[_cursor + 0u] = (unsigned char)(_value & 0xFFu);
    _out[_cursor + 1u] = (unsigned char)((_value >> 8) & 0xFFu);
    _out[_cursor + 2u] = (unsigned char)((_value >> 16) & 0xFFu);
    _out[_cursor + 3u] = (unsigned char)((_value >> 24) & 0xFFu);

    return;
}

/*
d_parse_program_write
  Explicitly little-endian, field by field, rather than a memory image: an image
would carry capacities, ownership flags, and padding, and would not survive a
move between targets. This is the format that makes a compiled program a build
artifact.
*/
size_t
d_parse_program_write(
    const struct dj_parse_program* _program,
    void*                          _out,
    size_t                         _size
)
{
    if (!_program)
    {
        return 0u;
    }

    const size_t code_bytes  = (size_t)_program->count * 12u;
    const size_t pool_bytes  = (size_t)_program->pool.used;
    const size_t entry_bytes = (size_t)_program->pool.count * 8u;
    const size_t needed      = (size_t)D_INTERNAL_PROGRAM_HEADER +
                               code_bytes + pool_bytes + entry_bytes;

    // measure-only, or too small to fill: report the size and write nothing
    if ( (!_out) ||
         (_size < needed) )
    {
        return needed;
    }

    unsigned char* const out = (unsigned char*)_out;

    d_internal_put32(out,
                     _size,
                     0u,
                     (uint32_t)D_INTERNAL_PROGRAM_MAGIC);
    d_internal_put32(out,
                     _size,
                     4u,
                     (uint32_t)D_INTERNAL_PROGRAM_FORMAT);
    d_internal_put32(out,
                     _size,
                     8u,
                     (uint32_t)_program->family);
    d_internal_put32(out,
                     _size,
                     12u,
                     _program->entry);
    d_internal_put32(out,
                     _size,
                     16u,
                     _program->count);
    d_internal_put32(out,
                     _size,
                     20u,
                     _program->pool.count);
    d_internal_put32(out,
                     _size,
                     24u,
                     _program->pool.used);
    d_internal_put32(out,
                     _size,
                     28u,
                     0u);

    size_t cursor = (size_t)D_INTERNAL_PROGRAM_HEADER;

    // instructions, field by field, so the layout is the format's and not the
    // compiler's
    for (uint32_t pc = 0u; pc < _program->count; pc++)
    {
        d_internal_put32(out,
                         _size,
                         cursor,
                         (uint32_t)_program->code[pc].op);
        d_internal_put32(out,
                         _size,
                         cursor + 4u,
                         (uint32_t)_program->code[pc].a);
        d_internal_put32(out,
                         _size,
                         cursor + 8u,
                         (uint32_t)_program->code[pc].b);

        cursor += 12u;
    }

    // the pool's entry table, then its bytes
    for (uint32_t index = 0u; index < _program->pool.count; index++)
    {
        d_internal_put32(out,
                         _size,
                         cursor,
                         _program->pool.entries[index].offset);
        d_internal_put32(out,
                         _size,
                         cursor + 4u,
                         _program->pool.entries[index].length);

        cursor += 8u;
    }

    if (pool_bytes > 0u)
    {
        memcpy(out + cursor,
               _program->pool.bytes,
               pool_bytes);
    }

    return needed;
}

// dj_internal_program_header
//   struct: the counts a written program's header gives, read and checked
// against the bytes there are.
struct dj_internal_program_header
{
    uint32_t family;
    uint32_t entry;
    uint32_t count;
    uint32_t pool_count;
    uint32_t pool_used;
};

/**
 * @brief Reports that what a program is read into could not be had.
 *
 * @param[in,out] _diag  the sink to report through; may be NULL.
 * @param[in]     _what  what it was: "program", or its "pool".
 * @param[in]     _heap  whether the build gives it the heap: out of memory
 *                       where it does, and no storage at all where it does not.
 */
static void
d_internal_program_no_storage(
    struct dj_parse_diag_sink* _diag,
    const char*                _what,
    bool                       _heap
)
{
    const struct dj_parse_diag_fact facts[2] =
    {
        d_parse_diag_fact_text("what",
                               _what,
                               (uint32_t)strlen(_what)),
        d_parse_diag_fact_flag("no_heap",
                               1)
    };

    d_internal_program_error(_diag,
                             (_heap) ? (int)D_PARSE_DIAG_OUT_OF_MEMORY
                                     : (int)D_PARSE_DIAG_CAPACITY,
                             d_parse_span_unknown(),
                             facts,
                             (_heap) ? 1u : 2u);

    return;
}

/**
 * @brief A count as a fact, of 64 bits whatever `unsigned long` holds.
 *
 * @param[in] _name   the fact's name.
 * @param[in] _value  the count.
 * @return the fact.
 */
static struct dj_parse_diag_fact
d_internal_program_fact(
    const char* _name,
    uint64_t    _value
)
{
    struct dj_parse_diag_fact fact =
        d_parse_diag_fact_unsigned(_name,
                                   (unsigned long)(_value & 0xFFFFFFFFu));

    fact.high = (uint32_t)(_value >> 32);

    return fact;
}

/**
 * @brief Reads a written program's header, checking its magic, its format
 *        and that its counts describe bytes that are there.
 *
 * @param[in]     _in      the buffer.
 * @param[in]     _size    the size of _in in bytes.
 * @param[out]    _header  receives the header's counts.
 * @param[in,out] _diag    the sink to report through; may be NULL.
 * @retval true   when the header is one this build reads.
 * @retval false  when it is not, reported.
 */
static bool
d_internal_read_header(
    const unsigned char*               _in,
    size_t                             _size,
    struct dj_internal_program_header* _header,
    struct dj_parse_diag_sink*         _diag
)
{
    uint64_t needed = (uint64_t)D_INTERNAL_PROGRAM_HEADER;
    bool     known  = true;

    // a buffer too short to hold a header cannot be checked field by field
    if (_size >= (size_t)D_INTERNAL_PROGRAM_HEADER)
    {
        _header->family     = d_load_le32(_in + 8u);
        _header->entry      = d_load_le32(_in + 12u);
        _header->count      = d_load_le32(_in + 16u);
        _header->pool_count = d_load_le32(_in + 20u);
        _header->pool_used  = d_load_le32(_in + 24u);

        // the format's own, and a family of 16 bits, as one is
        known = ( (d_load_le32(_in) ==
                   (uint32_t)D_INTERNAL_PROGRAM_MAGIC)   &&
                  (d_load_le32(_in + 4u) ==
                   (uint32_t)D_INTERNAL_PROGRAM_FORMAT)  &&
                  (_header->family <= (uint32_t)UINT16_MAX) );

        // in 64 bits, where no counts a header can hold wrap the sum
        needed += ((uint64_t)_header->count * 12u) +
                  ((uint64_t)_header->pool_count * 8u) +
                  (uint64_t)_header->pool_used;
    }

    // the counts must describe the bytes actually present, or they lie
    if ( (known) &&
         ((uint64_t)_size >= needed) )
    {
        return true;
    }

    const struct dj_parse_diag_fact facts[2] =
    {
        d_internal_program_fact("size",
                                (uint64_t)_size),
        d_internal_program_fact("needed",
                                needed)
    };

    // what is no program of this format needs nothing that can be told
    d_internal_program_error(_diag,
                             (int)D_PARSE_DIAG_BAD_FORMAT,
                             d_parse_span_unknown(),
                             facts,
                             (known) ? 2u : 0u);

    return false;
}

/**
 * @brief Reads one entry of a written program's pool into the program's.
 *
 * @param[in,out] _program  the program being read.
 * @param[in]     _bytes    the written pool's bytes.
 * @param[in]     _used     how many there are.
 * @param[in]     _entry    the entry as it is written: its offset, then its
 *                          length.
 * @param[in]     _index    which entry it is, from 0.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @retval true   when the program's pool holds it, under the same index.
 * @retval false  when it does not, reported.
 *
 * The operands name entries by index, so an entry that the pool would store
 * under another, as a repeat of an earlier one, is refused with the malformed
 * ones: no pool a program is written from holds either.
 */
static bool
d_internal_read_entry(
    struct dj_parse_program*   _program,
    const unsigned char*       _bytes,
    uint32_t                   _used,
    const unsigned char*       _entry,
    uint32_t                   _index,
    struct dj_parse_diag_sink* _diag
)
{
    const uint32_t offset = d_load_le32(_entry);
    const uint32_t length = d_load_le32(_entry + 4u);

    // an entry must lie inside the blob it claims to index, its end reckoned in
    // 64 bits, where it cannot wrap
    const char* const misplaced =
        (((uint64_t)offset + (uint64_t)length) > (uint64_t)_used)
        ? "outside the pool"
        : (length == 0u) ? "empty"
                         : NULL;
    const uint32_t    stored    =
        (misplaced) ? D_PARSE_POOL_NONE
                    : d_parse_pool_intern(&_program->pool,
                                          _bytes + offset,
                                          length);

    // where its operands look for it
    if (stored == _index)
    {
        return true;
    }

    // a blob the pool cannot hold
    if ( (!misplaced) &&
         (stored == D_PARSE_POOL_NONE) )
    {
        d_internal_program_no_storage(
            _diag,
            "pool",
            (D_INTERNAL_PARSE_POOL_HEAP == 1));

        return false;
    }

    const char* const               fault    = (misplaced)
                                               ? misplaced
                                               : "a repeat of another";
    const struct dj_parse_diag_fact facts[2] =
    {
        d_parse_diag_fact_unsigned("entry",
                                   (unsigned long)_index),
        d_parse_diag_fact_text("fault",
                               fault,
                               (uint32_t)strlen(fault))
    };

    d_internal_program_error(_diag,
                             (int)D_PARSE_DIAG_BAD_FORMAT,
                             d_parse_span_unknown(),
                             facts,
                             2u);

    return false;
}

/**
 * @brief Reads a written program's instructions and pool into a program
 *        made for them.
 *
 * @param[in,out] _program  the program, empty, its family set.
 * @param[in]     _in       the buffer, its header checked.
 * @param[in]     _header   the header's counts.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @retval true   when every instruction and blob was read.
 * @retval false  when one was not; the caller releases the program.
 */
static bool
d_internal_read_body(
    struct dj_parse_program*                 _program,
    const unsigned char*                     _in,
    const struct dj_internal_program_header* _header,
    struct dj_parse_diag_sink*               _diag
)
{
    size_t cursor = (size_t)D_INTERNAL_PROGRAM_HEADER;

    // each instruction: its opcode and its two operands
    for (uint32_t pc = 0u; pc < _header->count; pc++)
    {
        const uint32_t op = d_load_le32(_in + cursor);
        const uint32_t a  = d_load_le32(_in + cursor + 4u);
        const uint32_t b  = d_load_le32(_in + cursor + 8u);

        // an opcode is 16 bits, and one that is not would run as another
        if (op > (uint32_t)UINT16_MAX)
        {
            d_internal_program_unknown_op(_diag,
                                          op,
                                          pc);

            return false;
        }

        // room was made for them all, so none is refused; one that was would
        // leave the rest misplaced
        if (d_parse_program_emit(_program,
                                 (int)op,
                                 (int32_t)a,
                                 (int32_t)b) < 0)
        {
            d_internal_program_no_storage(_diag,
                                          "program",
                                          true);

            return false;
        }

        cursor += 12u;
    }

    // re-intern each blob rather than copying the pool wholesale, so the
    // rebuilt pool is a pool this build produced and its invariants hold by
    // construction rather than by trust
    const size_t entries_at = cursor;
    const size_t bytes_at   = entries_at + ((size_t)_header->pool_count * 8u);

    for (uint32_t index = 0u; index < _header->pool_count; index++)
    {
        // each under the index it was written under
        if (!d_internal_read_entry(_program,
                                   _in + bytes_at,
                                   _header->pool_used,
                                   _in + entries_at + ((size_t)index * 8u),
                                   index,
                                   _diag))
        {
            return false;
        }
    }

    return true;
}

#if (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)

/**
 * @brief Gives a program being read its own storage, sized from the header.
 *
 * @param[in,out] _program  the program, released.
 * @param[in]     _header   the header read, whose count sizes the code.
 * @param[in,out] _diag     where the failure is reported; may be NULL.
 * @return true when the storage was had; false, reported, when it was not.
 *
 * At least one instruction's room, so an empty program still owns its code.
 */
static bool
d_internal_read_storage(
    struct dj_parse_program*                 _program,
    const struct dj_internal_program_header* _header,
    struct dj_parse_diag_sink*               _diag
)
{
    // storage for the instructions, at least one
    if (d_parse_program_init_heap(_program,
                                  (uint16_t)_header->family,
                                  (_header->count > 0u) ? _header->count
                                                        : 1u) != 0)
    {
        d_internal_program_no_storage(_diag,
                                      "program",
                                      true);

        return false;
    }

    return true;
}

#else

/**
 * @brief Reports that a program cannot be read: without the program's heap
 *        there is nowhere to read it into.
 *
 * @param[in,out] _program  the program, released.
 * @param[in]     _header   the header read.
 * @param[in,out] _diag     where the refusal is reported; may be NULL.
 * @return false, D_PARSE_DIAG_CAPACITY reported.
 */
static bool
d_internal_read_storage(
    struct dj_parse_program*                 _program,
    const struct dj_internal_program_header* _header,
    struct dj_parse_diag_sink*               _diag
)
{
    (void)_program;
    (void)_header;

    d_internal_program_no_storage(_diag,
                                  "program",
                                  false);

    return false;
}

#endif  // D_INTERNAL_PARSE_PROGRAM_HEAP

/*
d_parse_program_read
  Releases the program first, so any failure leaves it empty. The header is
validated before anything is allocated, and the code array is sized from the
header's count; the body reader's failure releases the program again. Without
D_INTERNAL_PARSE_PROGRAM_HEAP there is nowhere to read into, so the call reports
D_PARSE_DIAG_CAPACITY.
*/
int
d_parse_program_read(
    struct dj_parse_program*   _program,
    const void*                _in,
    size_t                     _size,
    struct dj_parse_diag_sink* _diag
)
{
    // nothing to read into, or nothing to read
    if ( (!_program) ||
         (!_in) )
    {
        return -1;
    }

    d_parse_program_release(_program);

    const unsigned char* const        in     = (const unsigned char*)_in;
    struct dj_internal_program_header header = {0};

    // a header this build does not read
    if (!d_internal_read_header(in,
                                _size,
                                &header,
                                _diag))
    {
        return -1;
    }

    // storage for the instructions, where the build has the heap
    if (!d_internal_read_storage(_program,
                                 &header,
                                 _diag))
    {
        return -1;
    }

    // a body that does not read leaves the program valid and empty
    if (!d_internal_read_body(_program,
                              in,
                              &header,
                              _diag))
    {
        d_parse_program_release(_program);

        return -1;
    }

    _program->entry = header.entry;

    return 0;
}

#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT

/**
 * @brief Renders one operand as its declared kind reads it, with the space
 *        before it.
 *
 * @param[in]  _program  the program, for its pool.
 * @param[in]  _kind     the operand's kind.
 * @param[in]  _value    the operand.
 * @param[out] _out      the buffer to write into.
 * @param[in]  _size     the size of _out in bytes, including the terminator.
 */
static void
d_internal_operand(
    const struct dj_parse_program* _program,
    uint8_t                        _kind,
    int32_t                        _value,
    char*                          _out,
    size_t                         _size
)
{
    switch (_kind)
    {
        case D_PARSE_OPERAND_TARGET:
            (void)snprintf(_out,
                           _size,
                           " -> %d",
                           (int)_value);
            break;

        case D_PARSE_OPERAND_CHARSET:
        {
            const struct dj_parse_charset* const set =
                d_parse_program_charset(_program,
                                        (uint32_t)_value);

            char rendered[96] = {0};

            // a missing set renders as nothing
            if (set)
            {
                (void)d_parse_charset_render(set,
                                             rendered,
                                             sizeof(rendered));
            }

            (void)snprintf(_out,
                           _size,
                           " %s",
                           rendered);
            break;
        }

        case D_PARSE_OPERAND_NAME:
            (void)snprintf(_out,
                           _size,
                           " %s",
                           d_parse_program_name(_program,
                                                (uint32_t)_value));
            break;

        case D_PARSE_OPERAND_BLOB:
            (void)snprintf(_out,
                           _size,
                           " blob#%d",
                           (int)_value);
            break;

        default:
            // an immediate, unless the slot is unused
            if (_value != (int32_t)D_PARSE_NO_OPERAND)
            {
                (void)snprintf(_out,
                               _size,
                               " %d",
                               (int)_value);
            }

            break;
    }

    return;
}

/*
d_parse_instr_format
  One disassembler for every family. The alternative - a fmt() per family - is
the same function written twice, and the second copy is the one that drifts.
*/
size_t
d_parse_instr_format(
    const struct dj_parse_program*  _program,
    const struct dj_parse_op_set*   _ops,
    const struct dj_parse_op_shape* _shapes,
    uint32_t                        _shapes_n,
    int32_t                         _pc,
    char*                           _out,
    size_t                          _size
)
{
    const struct dj_parse_instr* const instruction =
        d_parse_program_at(_program,
                           _pc);

    if (!instruction)
    {
        return 0u;
    }

    const char* const mnemonic = (_ops != NULL)
                                 ? d_parse_op_set_name(_ops,
                                                       (int)instruction->op)
                                 : "?";

    char   operands[192] = {0};
    size_t filled        = 0u;

    // render each operand the way its declared kind says to read it
    for (int which = 0; which < 2; which++)
    {
        const int32_t value = (which == 0) ? instruction->a : instruction->b;

        uint8_t kind = (uint8_t)D_PARSE_OPERAND_IMM;

        if ( (_shapes != NULL) &&
             (instruction->op < _shapes_n) )
        {
            kind = (which == 0) ? _shapes[instruction->op].a
                                : _shapes[instruction->op].b;
        }

        if (kind == (uint8_t)D_PARSE_OPERAND_NONE)
        {
            continue;
        }

        char piece[128] = {0};

        d_internal_operand(_program,
                           kind,
                           value,
                           piece,
                           sizeof(piece));

        const size_t room = sizeof(operands) - filled;
        const int    put  = snprintf(operands + filled,
                                     room,
                                     "%s",
                                     piece);

        if ( (put > 0) &&
             ((size_t)put < room) )
        {
            filled += (size_t)put;
        }
    }

    const int written = snprintf(_out,
                                 _size,
                                 "%4d%s %-10s%s",
                                 (int)_pc,
                                 ((instruction->flags &
                                   D_PARSE_INSTR_FLAG_TARGET) != 0u)
                                 ? ":"
                                 : " ",
                                 mnemonic,
                                 operands);

    return (written < 0) ? 0u : (size_t)written;
}

/*
d_parse_program_print
  Formats each instruction through d_parse_instr_format into one 256-byte stack
buffer, so a longer line is cut.
*/
void
d_parse_program_print(
    const struct dj_parse_program*  _program,
    const struct dj_parse_op_set*   _ops,
    const struct dj_parse_op_shape* _shapes,
    uint32_t                        _shapes_n
)
{
    if (!_program)
    {
        return;
    }

    char line[256] = {0};

    for (uint32_t pc = 0u; pc < _program->count; pc++)
    {
        (void)d_parse_instr_format(_program,
                                   _ops,
                                   _shapes,
                                   _shapes_n,
                                   (int32_t)pc,
                                   line,
                                   sizeof(line));

        printf("%s\n",
               line);
    }

    return;
}
