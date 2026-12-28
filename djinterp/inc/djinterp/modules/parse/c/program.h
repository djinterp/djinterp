/*******************************************************************************
* djinterp [parse]                                                     program.h
*
* The instruction stream a family's driver runs, and the container that holds
* one.
*   An instruction is twelve bytes of plain data: an opcode, a flag word, and
* two operands. Nothing in it points anywhere. That one property is what the
* whole pipeline above rests on - a program becomes memcpy-able, hashable as a
* cache key, writable to a file and readable back on another machine, handed to
* C or to a code generator without a fix-up pass, and a candidate for living in
* static storage as a literal type. An instruction carrying a string would
* forfeit every one of those at once; the variable-length operands live in the
* pool instead and the instruction carries an index.
*
*   FAMILY-PRIVATE, AND NOW CHECKABLE. A program records which family's opcode
* space it is written in. Invariant 2 said opcode spaces never collide because
* they are private; carrying the family identifier turns that from a rule
* people follow into one d_parse_program_verify enforces, which matters exactly
* when a second family arrives.
*
*   OPERANDS ARE UNTYPED HERE ON PURPOSE. `a` and `b` are int32 and this level
* does not know whether one is a branch target, a pool index, or an immediate.
* That is the family's business, and reserving it to the family is what lets a
* new family land without touching this file. What this level DOES know is how
* to verify what a family declares: see d_parse_program_verify.
*
*   Requires: c/djinterp.h, config/parse/cfg_parse.h, parse/c/charset.h,
*             parse/c/pool.h, parse/c/machine.h (the registry a program is
*             verified and disassembled against), parse/c/diagnostic.h.
*
* HOW TO USE
* ----------
*   Initialize a program on caller storage (d_parse_program_init) or on the heap
* (d_parse_program_init_heap), emit its instructions, intern its operands,
* and check it with d_parse_program_verify before a driver runs it. Write it
* out and read it back with d_parse_program_write and d_parse_program_read.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A program is data.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_PROGRAM_HEAP compiles the heap program;
* D_CFG_PARSE_PROGRAM_TRANSPORT compiles writing and reading;
* D_PARSE_PROGRAM_DEFAULT_CODE sizes it (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/program.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE INSTRUCTION
    ---------------
    1.  Constants
         1.  D_PARSE_NO_OPERAND
         2.  D_PARSE_KEEP
    2.  The type
         1.  dj_parse_instr
         2.  Instruction flags
              1.  D_PARSE_INSTR_FLAG_TARGET
              2.  D_PARSE_INSTR_FLAG_FAMILY
2.  THE PROGRAM
    -----------
    1.  Operand kinds
         1.  dj_parse_operand_kind
         2.  dj_parse_op_shape
    2.  The container
         1.  dj_parse_program
         2.  Program flags
              1.  D_PARSE_PROGRAM_OWNS_CODE
              2.  D_PARSE_PROGRAM_VERIFIED
3.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Building
    3.  Access
    4.  Verification
    5.  Identity and transport
    6.  Disassembly
*/

#ifndef DJINTERP_C_PARSE_PROGRAM_H
#define DJINTERP_C_PARSE_PROGRAM_H 1

// std
#include <stddef.h>                        // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_PROGRAM_* knobs
#include "./charset.h"              // dj_parse_charset, the class operand
#include "./diagnostic.h"           // the channel verification reports through
#include "./machine.h"  // dj_parse_op_set, what a program is verified and disassembled against
#include "./pool.h"                 // dj_parse_pool, the variable operands
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, int32_t,
                                                   // uint8_t, uint32_t, ...


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE INSTRUCTION
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSE_NO_OPERAND
//   constant: the operand value meaning "unused". Distinct from 0, which is a
// perfectly good branch target and pool index.
#define D_PARSE_NO_OPERAND          (-1)

// 1.1.2
// D_PARSE_KEEP
//   constant: passed to d_parse_program_patch in place of an operand to leave
// that operand as it is - so patching a forward branch target does not have
// to restate the operand beside it.
#define D_PARSE_KEEP                (-2147483647 - 1)

// 1.2    The type
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_instr
//   struct: one instruction. Twelve bytes, no padding, no pointers. Fixed
// field widths rather than `int`, so the layout is the same on every target
// and a written program reads back the same everywhere.
struct dj_parse_instr
{
    uint16_t op;
    uint16_t flags;
    int32_t  a;
    int32_t  b;
};

// 1.2.2
// Instruction flags

// 1.2.2.1
// D_PARSE_INSTR_FLAG_TARGET
//   constant: some branch in this program targets this instruction. Set by
// d_parse_program_verify, which already walks every branch. A code generator
// needs this to know where to place a label and would otherwise re-derive it
// with a scan of its own.
#define D_PARSE_INSTR_FLAG_TARGET   0x0001u

// 1.2.2.2
// D_PARSE_INSTR_FLAG_FAMILY
//   constant: the mask of flag bits reserved to the family. The low byte
// belongs to this level; a family numbers its own modifiers in the high byte.
//   CAUTION: prefer a new opcode to a flag whenever the difference is
// BEHAVIOURAL. A flag a handler branches on is a switch that escaped into the
// instruction, which is the thing the registry exists to avoid. Flags are for
// annotations every handler can ignore.
#define D_PARSE_INSTR_FLAG_FAMILY   0xFF00u


//==============================================================================
// 2.  THE PROGRAM
//==============================================================================

// 2.1    Operand kinds
//------------------------------------------------------------------------------
// 2.1.1
// dj_parse_operand_kind
//   enum: what an operand of a given opcode means. This level stores operands
// untyped; a family declares their meaning through a shape table so that
// verification, disassembly, and any future analysis can be written once here
// instead of once per family.
enum dj_parse_operand_kind
{
    D_PARSE_OPERAND_NONE    = 0,
    D_PARSE_OPERAND_IMM     = 1,
    D_PARSE_OPERAND_TARGET  = 2,
    D_PARSE_OPERAND_CHARSET = 3,
    D_PARSE_OPERAND_NAME    = 4,
    D_PARSE_OPERAND_BLOB    = 5
};

// 2.1.2
// dj_parse_op_shape
//   struct: what one opcode's operands mean, indexed by opcode alongside the
// family's op_set. A family builds a static array of these; passing it to
// verify is what lets this level check branch targets and pool indices without
// knowing a single opcode.
struct dj_parse_op_shape
{
    uint8_t a;
    uint8_t b;
};

// 2.2    The container
//------------------------------------------------------------------------------
// 2.2.1
// dj_parse_program
//   struct: an instruction stream, the pool its operands refer into, and the
// identity of the opcode space it is written in. The pool is a member rather
// than a pointer because the two are one artifact: an index means nothing
// without the pool it indexes, so they are written, read, hashed, and released
// together.
struct dj_parse_program
{
    struct dj_parse_instr* code;
    uint32_t               count;
    uint32_t               capacity;
    struct dj_parse_pool   pool;
    uint32_t               entry;
    uint16_t               family;
    uint16_t               format;
    uint8_t                flags;
    uint8_t                reserved[3];
};

// 2.2.2
// Program flags

// 2.2.2.1
// D_PARSE_PROGRAM_OWNS_CODE
//   constant: the instruction array was allocated by the program and is freed
// by d_parse_program_release.
#define D_PARSE_PROGRAM_OWNS_CODE   0x01u

// 2.2.2.2
// D_PARSE_PROGRAM_VERIFIED
//   constant: d_parse_program_verify has passed over this program since the
// last edit, so its branch targets are in range and its target flags are set.
// Cleared by any emit or patch.
#define D_PARSE_PROGRAM_VERIFIED    0x02u


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 3.1    Lifetime
//------------------------------------------------------------------------------
//   fixed-storage init leaves the pool empty; a caller wanting variable
// operands initialises program.pool itself through the pool API. The heap form
// does both, because the two allocations always travel together.
/**
 * @brief Initialises a program over a caller-supplied instruction array.
 *
 * @param[out]    _program   the program to initialise; ignored if NULL.
 * @param[in]     _family    the identifier of the opcode space this program is
 *                           written in.
 * @param[in,out] _code      storage for instructions; may be NULL for an empty
 *                           program.
 * @param[in]     _capacity  how many instructions _code holds.
 */
void
d_parse_program_init(
    struct dj_parse_program* _program,
    uint16_t                 _family,
    struct dj_parse_instr*   _code,
    uint32_t                 _capacity
);

#if (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)
/**
 * @brief Initialises a program over instruction storage and a pool it allocates
 *        and owns, both of which then grow on demand.
 *
 * @param[out] _program   the program to initialise; ignored if NULL.
 * @param[in]  _family    the identifier of the opcode space this program is
 *                        written in.
 * @param[in]  _capacity  instructions to reserve; 0 selects
 *                        D_PARSE_PROGRAM_DEFAULT_CODE.
 * @post on success the program owns its code and its pool owns its storage; on
 *       failure the program is left valid, empty, and owning nothing.
 * @return 0 on success; -1 if _program is NULL or an allocation was refused.
 */
D_NODISCARD
int
d_parse_program_init_heap(
    struct dj_parse_program* _program,
    uint16_t                 _family,
    uint32_t                 _capacity
);
#endif  // D_INTERNAL_PARSE_PROGRAM_HEAP

/**
 * @brief Empties a program for reuse, keeping its storage and its family.
 *
 * @param[in,out] _program  the program to empty; ignored if NULL.
 */
void
d_parse_program_reset(
    struct dj_parse_program* _program
);

/**
 * @brief Releases any storage the program owns, its pool included, and leaves
 *        it empty.
 *
 * @param[in,out] _program  the program to release; ignored if NULL.
 */
void
d_parse_program_release(
    struct dj_parse_program* _program
);

// 3.2    Building
//------------------------------------------------------------------------------
/**
 * @brief Appends one instruction and reports where it landed.
 *
 * @param[in,out] _program  the program to append to; may be NULL.
 * @param[in]     _op       the opcode, in this program's family's private
 *                          space.
 * @param[in]     _a        the first operand, or D_PARSE_NO_OPERAND.
 * @param[in]     _b        the second operand, or D_PARSE_NO_OPERAND.
 * @return the program counter of the new instruction, or -1 when the program is
 *         absent, the opcode does not fit the field, or storage could not be
 *         found.
 */
int32_t
d_parse_program_emit(
    struct dj_parse_program* _program,
    int                      _op,
    int32_t                  _a,
    int32_t                  _b
);

/**
 * @brief Replaces the operands of an instruction already emitted.
 *
 * @param[in,out] _program  the program to edit; may be NULL.
 * @param[in]     _pc       the counter d_parse_program_emit returned.
 * @param[in]     _a        the new first operand, or D_PARSE_KEEP.
 * @param[in]     _b        the new second operand, or D_PARSE_KEEP.
 * @return 0 on success; -1 when the program is absent or the counter is out of
 *         range.
 */
D_NODISCARD
int
d_parse_program_patch(
    struct dj_parse_program* _program,
    int32_t                  _pc,
    int32_t                  _a,
    int32_t                  _b
);

/**
 * @brief Interns a character class into the program's pool.
 *
 * @param[in,out] _program  the program whose pool to intern into; may be NULL.
 * @param[in]     _set      the class to store; may be NULL.
 * @return the index to carry in an operand, or D_PARSE_POOL_NONE on failure.
 */
uint32_t
d_parse_program_intern_charset(
    struct dj_parse_program*       _program,
    const struct dj_parse_charset* _set
);

/**
 * @brief Interns a name into the program's pool.
 *
 * @param[in,out] _program  the program whose pool to intern into; may be NULL.
 * @param[in]     _name     the name to store; may be NULL.
 * @return the index to carry in an operand, or D_PARSE_POOL_NONE on failure.
 */
uint32_t
d_parse_program_intern_name(
    struct dj_parse_program* _program,
    const char*              _name
);

// 3.3    Access
//------------------------------------------------------------------------------
/**
 * @brief The instruction at a program counter.
 *
 * @param[in] _program  the program to read; may be NULL.
 * @param[in] _pc       the program counter.
 * @return a pointer to the instruction, or NULL when the counter is out of
 *         range.
 */
D_INLINE
const struct dj_parse_instr*
d_parse_program_at(
    const struct dj_parse_program* _program,
    int32_t                        _pc
)
{
    // reject a missing program, absent code, and a counter outside the stream
    if ( (!_program)                         ||
         (!_program->code)                   ||
         (_pc < 0)                           ||
         ((uint32_t)_pc >= _program->count)  )
    {
        return NULL;
    }

    return &_program->code[_pc];
}

/**
 * @brief An interned character class, by the index an operand carries.
 *
 * @param[in] _program  the program whose pool to read; may be NULL.
 * @param[in] _index    the index d_parse_program_intern_charset returned.
 * @return a pointer to the class, or NULL when the index names no class-sized
 *         entry.
 */
D_INLINE
const struct dj_parse_charset*
d_parse_program_charset(
    const struct dj_parse_program* _program,
    uint32_t                       _index
)
{
    // no program, no pool
    if (!_program)
    {
        return NULL;
    }

    // a blob of the wrong size is not a class, whatever it was interned as
    if (d_parse_pool_length(&_program->pool,
                            _index) !=
        D_PARSE_CHARSET_BYTES)
    {
        return NULL;
    }

    return (const struct dj_parse_charset*)
           d_parse_pool_data(&_program->pool,
                             _index);
}

/**
 * @brief An interned name, by the index an operand carries.
 *
 * @param[in] _program  the program whose pool to read; may be NULL.
 * @param[in] _index    the index d_parse_program_intern_name returned.
 * @return the name, or "" when the index names no entry, or one that is not a
 *         string. Never NULL.
 */
D_INLINE
const char*
d_parse_program_name(
    const struct dj_parse_program* _program,
    uint32_t                       _index
)
{
    // no program, no name
    if (!_program)
    {
        return "";
    }

    const char* const name   = d_parse_pool_string(&_program->pool,
                                                   _index);
    const uint32_t    length = d_parse_pool_length(&_program->pool,
                                                   _index);

    // a blob with no terminator is not a name, whatever it was interned as
    if ( (length == 0u) ||
         (name[length - 1u] != '\0') )
    {
        return "";
    }

    return name;
}

// 3.4    Verification
//------------------------------------------------------------------------------
/**
 * @brief Checks a program against the registry that will run it and the operand
 *        shapes its family declares.
 *
 * @param[in,out] _program   the program to verify and annotate; may be NULL.
 * @param[in]     _ops       the registry that will run it; may be NULL to skip
 *                           the opcode and family checks and verify structure
 *                           only.
 * @param[in]     _shapes    the family's operand-kind table, indexed by opcode;
 *                           may be NULL to skip operand checks.
 * @param[in]     _shapes_n  how many opcodes _shapes describes.
 * @param[in,out] _diag      the sink to report through; may be NULL.
 * @post on success D_PARSE_PROGRAM_VERIFIED is set and every branch target
 *       carries D_PARSE_INSTR_FLAG_TARGET.
 * @return 0 if the program is usable; -1 otherwise, with every problem found
 *         reported rather than only the first.
 */
D_NODISCARD
int
d_parse_program_verify(
    struct dj_parse_program*        _program,
    const struct dj_parse_op_set*   _ops,
    const struct dj_parse_op_shape* _shapes,
    uint32_t                        _shapes_n,
    struct dj_parse_diag_sink*      _diag
);

// 3.5    Identity and transport
//------------------------------------------------------------------------------
//   the three things the POD instruction was chosen for. hash is a cache key
// over the whole artifact; write and read move one between processes, runs, or
// machines, in a defined little-endian layout rather than as a memory image.
/**
 * @brief A 64-bit digest of a whole program - its family, entry, instructions,
 *        and pool.
 *
 * @param[in] _program  the program to digest; may be NULL.
 * @return the digest.
 */
uint64_t
d_parse_program_hash(
    const struct dj_parse_program* _program
);

#if (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)
/**
 * @brief Writes a program to a buffer in the transport format.
 *
 * @param[in]     _program  the program to write; may be NULL.
 * @param[in,out] _out      the buffer; may be NULL to measure.
 * @param[in]     _size     the size of _out in bytes.
 * @return the number of bytes the whole program occupies - so a return greater
 *         than _size means nothing was written and the caller should retry with
 *         that size.
 */
size_t
d_parse_program_write(
    const struct dj_parse_program* _program,
    void*                          _out,
    size_t                         _size
);

/**
 * @brief Reads a program written by d_parse_program_write.
 *
 * @warning The buffer is untrusted. Every count is checked against the bytes
 *          actually present before anything is copied, and every pool entry is
 *          checked to lie inside the blob it claims to index, because a program
 *          is an instruction stream somebody will run.
 *
 * @param[out]    _program  receives the program; must not be NULL. Released
 *                          first.
 * @param[in]     _in       the buffer to read; must not be NULL.
 * @param[in]     _size     the size of _in in bytes.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 0 on success; -1 on a malformed buffer or an allocation failure, with
 *         the program left valid and empty.
 */
D_NODISCARD
int
d_parse_program_read(
    struct dj_parse_program*   _program,
    const void*                _in,
    size_t                     _size,
    struct dj_parse_diag_sink* _diag
);
#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT

// 3.6    Disassembly
//------------------------------------------------------------------------------
//   names come from the registry and operand meanings from the shape table, so
// this is one disassembler for every family rather than a fmt() per family.
/**
 * @brief Renders one instruction, taking its mnemonic from the registry and its
 *        operand meanings from the shape table.
 *
 * @param[in]  _program   the program to read; may be NULL.
 * @param[in]  _ops       the registry supplying mnemonics; may be NULL, which
 *                        renders opcodes numerically.
 * @param[in]  _shapes    the family's operand-kind table; may be NULL, which
 *                        renders operands numerically.
 * @param[in]  _shapes_n  how many opcodes _shapes describes.
 * @param[in]  _pc        the instruction to render.
 * @param[out] _out       the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size      the size of _out in bytes, including the terminator.
 * @return the number of characters the full rendering would occupy, excluding
 *         the terminator.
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
);

/**
 * @brief Writes a whole program to stdout, one instruction per line.
 *
 * @note Diagnostics and build checks only.
 *
 * @param[in] _program   the program to print; ignored if NULL.
 * @param[in] _ops       the registry supplying mnemonics; may be NULL.
 * @param[in] _shapes    the family's operand-kind table; may be NULL.
 * @param[in] _shapes_n  how many opcodes _shapes describes.
 */
void
d_parse_program_print(
    const struct dj_parse_program*  _program,
    const struct dj_parse_op_set*   _ops,
    const struct dj_parse_op_shape* _shapes,
    uint32_t                        _shapes_n
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSE_PROGRAM_H
