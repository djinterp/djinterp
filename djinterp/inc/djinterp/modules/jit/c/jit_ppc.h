/*******************************************************************************
* djinterp [jit]                                                       jit_ppc.h
*
* djinterp PowerPC (PPC32 / PPC64) JIT encoder (fixed-width 32-bit words):
*   The PowerPC half of the djinterp JIT. Like MIPS and RISC-V, the PPC32 and
* PPC64 base encodings are identical (register width is not encoded), so
* one module serves both; PPC64 adds the doubleword instructions (ld/std, the
* rld* rotates, mulld/divd, sld/srd, extsw/cntlzd), isolated in section L and
* invalid on a 32-bit target.
*
*   NO DELAY SLOTS: unlike MIPS, a PowerPC branch takes effect immediately; the
* instruction after a branch is NOT executed unconditionally. Nothing is
* required of the caller.
*
*   CONDITION MODEL: PowerPC does not branch on registers directly. A compare
* (cmpw/cmpwi/...) sets a 4-bit field of the condition register (CR0-CR7); a
* conditional branch tests one bit of that field. So 'branch if r3 == 0' is
* cmpwi CR0, r3, 0 followed by beq CR0, target. The bit order within a CR field
* is LT(0), GT(1), EQ(2), SO(3); beq/bne/blt/bge/bgt/ble build the right test.
*
*   ENDIANNESS: instruction words are emitted little-endian (the ppc64le
* convention that dominates Linux on POWER, and matching the buffer's emit
* primitives). A big-endian target (AIX, most PPC32, embedded, consoles) would
* require byte-swapped emission.
*
*   Forms used: D (opcode, two regs, 16-bit imm), X / XO (opcode 31 + a 10-bit
* extended opcode), M / MD (rotate-and-mask), I (b/bl), B (bc), XL (blr/bctr),
* DS (ld/std), XFX (mtlr/mflr). Branch targets are dj_jit_label. All encodings
* verified via llvm-mc (powerpc64le / powerpc64).
*
*   Registers are the 32 GPRs (R0-R31); R0 reads as literal 0 in the base
* operand of addi and the load/store forms. Condition fields are CR0-CR7; link
* and count registers are reached through mtlr/mflr and mtctr/mfctr.
*
*   NAMING CONVENTION:
*     D_JIT_PPC_REG_[n]    - a GPR operand number (0-31)
*     D_JIT_PPC_CR[n]      - a condition-register field number (0-7)
*     d_jit_ppc_emit_*     - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_ppc_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_POWERPC32 or D_ENV_JIT_TARGET_POWERPC64 (env_jit.h) is 1.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are jit.h's and
* env_jit.h's, which serve every encoder.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/jit/c/jit_ppc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MODULE MARKER
    -------------
2.  REGISTER AND CONDITION-FIELD NUMBERS
    ------------------------------------
3.  INSTRUCTION EMITTERS
    --------------------
    1.  Integer arithmetic (XO-form)
    2.  Arithmetic with immediate (D-form; ra = R0 means literal 0)
    3.  Logical (X-form: ra is the destination)
    4.  Logical with immediate (D-form, unsigned; ra is the destination)
    5.  Sign-extend / count-leading-zeros (X-form, ra is the destination)
    6.  Shifts (X-form register; ra is the destination)
    7.  Rotate-and-mask (M-form)
    8.  Loads (D-form; ra = R0 means base 0)
    9.  Stores (D-form; ra = R0 means base 0)
    10. Compares (set a CR field; _crf is CR0-CR7)
    11. Branches (I-/B-form PC-relative to dj_jit_label; XL-form via LR/CTR)
    12. Link / count register moves (XFX-form)
    13. Pseudo-instructions
    14. PPC64-ONLY (invalid on a 32-bit target)
    15. Diagnostics
*/

#ifndef DJINTERP_C_JIT_PPC_H
#define DJINTERP_C_JIT_PPC_H 1

// djinterp
#include "jit.h"  // dj_jit_buffer, its emit primitives, labels
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64 (floor)


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  MODULE MARKER
//==============================================================================
// D_JIT_PPC_ENCODING
//   feature: 1, indicating the PowerPC encoder is available.
#ifndef D_JIT_PPC_ENCODING
    #define D_JIT_PPC_ENCODING 1
#endif  // D_JIT_PPC_ENCODING


//==============================================================================
// 2.  REGISTER AND CONDITION-FIELD NUMBERS
//==============================================================================
//   The 32 general-purpose registers R0-R31, and the eight condition-register
// fields CR0-CR7. R0 denotes the literal value 0 (not the register) when used
// as the base of addi/addis or a load/store; CR0 is the field the '.' record
// forms and the simple compares target by default.

// D_JIT_PPC_REG_R0
//   constant: general-purpose register r0's number; as the base of addi, addis,
// a load or a store it means the value 0, not the register.
#define D_JIT_PPC_REG_R0     0

// D_JIT_PPC_REG_R1
//   constant: general-purpose register r1's number.
#define D_JIT_PPC_REG_R1     1

// D_JIT_PPC_REG_R2
//   constant: general-purpose register r2's number.
#define D_JIT_PPC_REG_R2     2

// D_JIT_PPC_REG_R3
//   constant: general-purpose register r3's number.
#define D_JIT_PPC_REG_R3     3

// D_JIT_PPC_REG_R4
//   constant: general-purpose register r4's number.
#define D_JIT_PPC_REG_R4     4

// D_JIT_PPC_REG_R5
//   constant: general-purpose register r5's number.
#define D_JIT_PPC_REG_R5     5

// D_JIT_PPC_REG_R6
//   constant: general-purpose register r6's number.
#define D_JIT_PPC_REG_R6     6

// D_JIT_PPC_REG_R7
//   constant: general-purpose register r7's number.
#define D_JIT_PPC_REG_R7     7

// D_JIT_PPC_REG_R8
//   constant: general-purpose register r8's number.
#define D_JIT_PPC_REG_R8     8

// D_JIT_PPC_REG_R9
//   constant: general-purpose register r9's number.
#define D_JIT_PPC_REG_R9     9

// D_JIT_PPC_REG_R10
//   constant: general-purpose register r10's number.
#define D_JIT_PPC_REG_R10    10

// D_JIT_PPC_REG_R11
//   constant: general-purpose register r11's number.
#define D_JIT_PPC_REG_R11    11

// D_JIT_PPC_REG_R12
//   constant: general-purpose register r12's number.
#define D_JIT_PPC_REG_R12    12

// D_JIT_PPC_REG_R13
//   constant: general-purpose register r13's number.
#define D_JIT_PPC_REG_R13    13

// D_JIT_PPC_REG_R14
//   constant: general-purpose register r14's number.
#define D_JIT_PPC_REG_R14    14

// D_JIT_PPC_REG_R15
//   constant: general-purpose register r15's number.
#define D_JIT_PPC_REG_R15    15

// D_JIT_PPC_REG_R16
//   constant: general-purpose register r16's number.
#define D_JIT_PPC_REG_R16    16

// D_JIT_PPC_REG_R17
//   constant: general-purpose register r17's number.
#define D_JIT_PPC_REG_R17    17

// D_JIT_PPC_REG_R18
//   constant: general-purpose register r18's number.
#define D_JIT_PPC_REG_R18    18

// D_JIT_PPC_REG_R19
//   constant: general-purpose register r19's number.
#define D_JIT_PPC_REG_R19    19

// D_JIT_PPC_REG_R20
//   constant: general-purpose register r20's number.
#define D_JIT_PPC_REG_R20    20

// D_JIT_PPC_REG_R21
//   constant: general-purpose register r21's number.
#define D_JIT_PPC_REG_R21    21

// D_JIT_PPC_REG_R22
//   constant: general-purpose register r22's number.
#define D_JIT_PPC_REG_R22    22

// D_JIT_PPC_REG_R23
//   constant: general-purpose register r23's number.
#define D_JIT_PPC_REG_R23    23

// D_JIT_PPC_REG_R24
//   constant: general-purpose register r24's number.
#define D_JIT_PPC_REG_R24    24

// D_JIT_PPC_REG_R25
//   constant: general-purpose register r25's number.
#define D_JIT_PPC_REG_R25    25

// D_JIT_PPC_REG_R26
//   constant: general-purpose register r26's number.
#define D_JIT_PPC_REG_R26    26

// D_JIT_PPC_REG_R27
//   constant: general-purpose register r27's number.
#define D_JIT_PPC_REG_R27    27

// D_JIT_PPC_REG_R28
//   constant: general-purpose register r28's number.
#define D_JIT_PPC_REG_R28    28

// D_JIT_PPC_REG_R29
//   constant: general-purpose register r29's number.
#define D_JIT_PPC_REG_R29    29

// D_JIT_PPC_REG_R30
//   constant: general-purpose register r30's number.
#define D_JIT_PPC_REG_R30    30

// D_JIT_PPC_REG_R31
//   constant: general-purpose register r31's number.
#define D_JIT_PPC_REG_R31    31

// D_JIT_PPC_CR0
//   constant: condition register field cr0's number; the field the '.' record
// forms and the simple compares set by default.
#define D_JIT_PPC_CR0        0

// D_JIT_PPC_CR1
//   constant: condition register field cr1's number.
#define D_JIT_PPC_CR1        1

// D_JIT_PPC_CR2
//   constant: condition register field cr2's number.
#define D_JIT_PPC_CR2        2

// D_JIT_PPC_CR3
//   constant: condition register field cr3's number.
#define D_JIT_PPC_CR3        3

// D_JIT_PPC_CR4
//   constant: condition register field cr4's number.
#define D_JIT_PPC_CR4        4

// D_JIT_PPC_CR5
//   constant: condition register field cr5's number.
#define D_JIT_PPC_CR5        5

// D_JIT_PPC_CR6
//   constant: condition register field cr6's number.
#define D_JIT_PPC_CR6        6

// D_JIT_PPC_CR7
//   constant: condition register field cr7's number.
#define D_JIT_PPC_CR7        7


//==============================================================================
// 3.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands into the correct form and emits one 32-bit word.
// The destination is the first operand, following PowerPC mnemonic order (for
// the logical and shift forms the architecture places that register in the RA
// field; the encoders handle it). Returns 0 on success, -1 on an emit,
// immediate-range, or branch-range error. D-form immediates are signed 16-bit
// unless noted unsigned; DS-form displacements must be a multiple of 4.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 3.1    Integer arithmetic (XO-form)
//------------------------------------------------------------------------------
/**
 * @brief Emits add rt, ra, rb (rt = ra + rb).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_add(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits subf rt, ra, rb (rt = rb - ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_subf(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits addc rt, ra, rb (carry out).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_addc(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits adde rt, ra, rb (extend carry).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_adde(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits subfc rt, ra, rb (rt = rb - ra, carry).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_subfc(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits subfe rt, ra, rb (rt = ~ra + rb + CA).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_subfe(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits neg rt, ra (rt = -ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_neg(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra
);

/**
 * @brief Emits mullw rt, ra, rb (low 32 of product).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mullw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits mulhw rt, ra, rb (high 32, signed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mulhw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits mulhwu rt, ra, rb (high 32, unsigned).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mulhwu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits divw rt, ra, rb (signed 32/32).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_divw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits divwu rt, ra, rb (unsigned 32/32).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_divwu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

// 3.2    Arithmetic with immediate (D-form; ra = R0 means literal 0)
//------------------------------------------------------------------------------
/**
 * @brief Emits addi rt, ra, #si (rt = (ra|0) + si).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _si   the signed 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_addi(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
);

/**
 * @brief Emits addis rt, ra, #si (rt = (ra|0) + (si<<16)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _si   the signed 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_addis(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
);

/**
 * @brief Emits addic rt, ra, #si (carry out).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _si   the signed 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_addic(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
);

/**
 * @brief Emits subfic rt, ra, #si (rt = si - ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _si   the signed 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_subfic(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
);

/**
 * @brief Emits mulli rt, ra, #si (low 32 of ra*si).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _si   the signed 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mulli(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
);

// 3.3    Logical (X-form: ra is the destination)
//------------------------------------------------------------------------------
/**
 * @brief Emits and ra, rs, rb (ra = rs & rb).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_and(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits or ra, rs, rb (ra = rs | rb).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_or(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits xor ra, rs, rb (ra = rs ^ rb).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_xor(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits nand ra, rs, rb (ra = ~(rs & rb)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_nand(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits nor ra, rs, rb (ra = ~(rs | rb)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_nor(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits andc ra, rs, rb (ra = rs & ~rb).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_andc(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits orc ra, rs, rb (ra = rs | ~rb).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_orc(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits eqv ra, rs, rb (ra = ~(rs ^ rb)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_eqv(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

// 3.4    Logical with immediate (D-form, unsigned; ra is the destination)
//------------------------------------------------------------------------------
/**
 * @brief Emits andi. ra, rs, #ui (sets CR0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_andi_(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
);

/**
 * @brief Emits andis. ra, rs, #ui (ui<<16, sets CR0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_andis_(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
);

/**
 * @brief Emits ori ra, rs, #ui (ra = rs | ui).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_ori(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
);

/**
 * @brief Emits oris ra, rs, #ui (ra = rs | (ui<<16)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_oris(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
);

/**
 * @brief Emits xori ra, rs, #ui (ra = rs ^ ui).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_xori(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
);

/**
 * @brief Emits xoris ra, rs, #ui (ra = rs ^ (ui<<16)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_xoris(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
);

// 3.5    Sign-extend / count-leading-zeros (X-form, ra is the destination)
//------------------------------------------------------------------------------
/**
 * @brief Emits extsb ra, rs (sign-extend byte).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_extsb(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
);

/**
 * @brief Emits extsh ra, rs (sign-extend halfword).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_extsh(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
);

/**
 * @brief Emits cntlzw ra, rs (count leading zero bits, 32).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_cntlzw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
);

// 3.6    Shifts (X-form register; ra is the destination)
//------------------------------------------------------------------------------
/**
 * @brief Emits slw ra, rs, rb (shift left word).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_slw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits srw ra, rs, rb (shift right word, logical).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_srw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits sraw ra, rs, rb (shift right word, arithmetic).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_sraw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits srawi ra, rs, #_sh (arithmetic right shift, _sh 0-31).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_srawi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh
);

// 3.7    Rotate-and-mask (M-form)
//------------------------------------------------------------------------------
/**
 * @brief Emits rlwinm ra, rs, sh, mb, me - rotate rs left sh, keep mask
 *        [mb:me].
 *
 * @note Covers word shifts, extracts, and clears (_sh/_mb/_me each 0-31).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @param[in]     _mb   the first bit of the mask, mb.
 * @param[in]     _me   the last bit of the mask, me.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rlwinm(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb,
    unsigned       _me
);

/**
 * @brief Emits rlwimi ra, rs, sh, mb, me - rotate-insert under mask [mb:me].
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @param[in]     _mb   the first bit of the mask, mb.
 * @param[in]     _me   the last bit of the mask, me.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rlwimi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb,
    unsigned       _me
);

/**
 * @brief Emits rlwnm ra, rs, rb, mb, me - rotate by rb, keep mask [mb:me].
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @param[in]     _mb   the first bit of the mask, mb.
 * @param[in]     _me   the last bit of the mask, me.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rlwnm(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb,
    unsigned       _mb,
    unsigned       _me
);

// 3.8    Loads (D-form; ra = R0 means base 0)
//------------------------------------------------------------------------------
/**
 * @brief Emits lbz rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lbz(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lhz rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lhz(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lha rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lha(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lwz rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lwz(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lbzu rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lbzu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lwzu rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lwzu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lbzx rt, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lbzx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits lhzx rt, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lhzx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits lwzx rt, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lwzx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

// 3.9    Stores (D-form; ra = R0 means base 0)
//------------------------------------------------------------------------------
/**
 * @brief Emits stb rs, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stb(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits sth rs, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_sth(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits stw rs, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stw(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits stwu rs, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stwu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits stbx rs, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stbx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits sthx rs, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_sthx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits stwx rs, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stwx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
);

// 3.10   Compares (set a CR field; _crf is CR0-CR7)
//------------------------------------------------------------------------------
/**
 * @brief Emits cmpw crf, ra, rb (signed 32-bit compare).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _crf  the condition register field, 0 to 7.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_cmpw(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits cmpwi crf, ra, #si (signed 32-bit compare).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _crf  the condition register field, 0 to 7.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _si   the signed 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_cmpwi(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    int32_t        _si
);

/**
 * @brief Emits cmplw crf, ra, rb (unsigned 32-bit compare).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _crf  the condition register field, 0 to 7.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_cmplw(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits cmplwi crf, ra, #ui (unsigned 32-bit compare).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _crf  the condition register field, 0 to 7.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_cmplwi(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    uint32_t       _ui
);

// 3.11   Branches (I-/B-form PC-relative to dj_jit_label; XL-form via LR/CTR)
//------------------------------------------------------------------------------
/**
 * @brief Emits b _target - unconditional branch (+/-32 MB).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bl _target - branch and link (call); sets LR.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bc bo, bi, _target - raw conditional branch (+/-32 KB). bo
 *        selects the test, bi the CR bit (4*crf + LT0/GT1/EQ2/SO3).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _bo      the BO field, which selects the test.
 * @param[in]     _bi      the BI field, the condition register bit tested.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_bc(
    dj_jit_buffer* _buf,
    unsigned       _bo,
    unsigned       _bi,
    dj_jit_label*  _target
);

/**
 * @brief Emits beq crf, _target (branch if crf shows == 0).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _crf     the condition register field, 0 to 7.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_beq(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bne crf, _target (branch if crf shows != 0).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _crf     the condition register field, 0 to 7.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_bne(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
);

/**
 * @brief Emits blt crf, _target (branch if crf shows < 0).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _crf     the condition register field, 0 to 7.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_blt(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bge crf, _target (branch if crf shows >= 0).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _crf     the condition register field, 0 to 7.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_bge(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bgt crf, _target (branch if crf shows > 0).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _crf     the condition register field, 0 to 7.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_bgt(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
);

/**
 * @brief Emits ble crf, _target (branch if crf shows <= 0).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _crf     the condition register field, 0 to 7.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_ppc_emit_ble(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
);

/**
 * @brief Emits blr - return (branch to LR).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_blr(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits bctr - jump to CTR.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_bctr(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits bctrl - call via CTR; sets LR.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_bctrl(
    dj_jit_buffer* _buf
);

// 3.12   Link / count register moves (XFX-form)
//------------------------------------------------------------------------------
/**
 * @brief Emits mflr rt (rt = LR).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mflr(
    dj_jit_buffer* _buf,
    int            _rt
);

/**
 * @brief Emits mtlr rs (LR = rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mtlr(
    dj_jit_buffer* _buf,
    int            _rs
);

/**
 * @brief Emits mfctr rt (rt = CTR).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mfctr(
    dj_jit_buffer* _buf,
    int            _rt
);

/**
 * @brief Emits mtctr rs (CTR = rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mtctr(
    dj_jit_buffer* _buf,
    int            _rs
);

// 3.13   Pseudo-instructions
//------------------------------------------------------------------------------
/**
 * @brief Emits mr ra, rs - move register (or ra, rs, rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mr(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
);

/**
 * @brief Loads a 32-bit immediate into rt: addi when it fits a signed 16-bit
 *        field, else lis+ori (sign-extended into a 64-bit reg on PPC64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_li(
    dj_jit_buffer* _buf,
    int            _rt,
    int32_t        _imm
);

/**
 * @brief Emits lis rt, #_ui (rt = ui << 16).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ui   the unsigned 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lis(
    dj_jit_buffer* _buf,
    int            _rt,
    uint32_t       _ui
);

/**
 * @brief Emits nop (ori 0, 0, 0 = 0x60000000).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_nop(
    dj_jit_buffer* _buf
);

// 3.14   PPC64-ONLY (invalid on a 32-bit target)
//------------------------------------------------------------------------------
/**
 * @brief Emits mulld rt, ra, rb (low 64 of product).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mulld(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits mulhd rt, ra, rb (high 64, signed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_mulhd(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits divd rt, ra, rb (signed 64/64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_divd(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits divdu rt, ra, rb (unsigned 64/64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_divdu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits extsw ra, rs (sign-extend word to 64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_extsw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
);

/**
 * @brief Emits cntlzd ra, rs (count leading zeros, 64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_cntlzd(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
);

/**
 * @brief Emits sld ra, rs, rb (shift left doubleword).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_sld(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits srd ra, rs, rb (shift right dword, logical).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_srd(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits srad ra, rs, rb (shift right dword, arithmetic).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_srad(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
);

/**
 * @brief Emits sradi ra, rs, #_sh (arithmetic right shift, _sh 0-63).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_sradi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh
);

/**
 * @brief Emits rldicl ra, rs, sh, mb - 64-bit rotate, clear left of mb (_sh/_mb
 *        0-63).
 *
 * @note The doubleword workhorse for shifts and masks.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @param[in]     _mb   the first bit of the mask, mb.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rldicl(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb
);

/**
 * @brief Emits rldicr ra, rs, sh, me - 64-bit rotate, clear right of me.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @param[in]     _me   the last bit of the mask, me.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rldicr(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _me
);

/**
 * @brief Emits rldic ra, rs, sh, mb - 64-bit rotate then clear.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @param[in]     _mb   the first bit of the mask, mb.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rldic(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb
);

/**
 * @brief Emits rldimi ra, rs, sh, mb - 64-bit rotate-insert under mask.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _sh   the shift or rotate amount.
 * @param[in]     _mb   the first bit of the mask, mb.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_rldimi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb
);

/**
 * @brief Emits ld rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_ld(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits ldu rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_ldu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits lwa rt, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_lwa(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits ldx rt, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_ldx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
);

/**
 * @brief Emits std rs, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_std(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits stdu rs, _d(ra).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _d    the signed displacement.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stdu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
);

/**
 * @brief Emits stdx rs, ra, rb (indexed).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _ra   the ra register, 0 to 31.
 * @param[in]     _rb   the rb register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_ppc_emit_stdx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
);

// 3.15   Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the reg register, 0 to 31.
 * @return the GPR name ("r0".."r31") or "?".
 */
const char*
d_jit_ppc_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_PPC_H
