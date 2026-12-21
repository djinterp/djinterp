/*******************************************************************************
* djinterp [jit]                                                       jit_arm.h
*
* djinterp AArch32 / ARM (A32) JIT encoder (fixed-width ARM instructions):
*   The 32-bit ARM half of the djinterp JIT, targeting the A32 instruction set
* (ARMv7). Every instruction is one 32-bit little-endian word; each emitter
* packs fields into a base opcode and emits it with d_jit_emit_u32. It is
* wholly separate from the AArch64 encoder (jit_arm64.h) - A32 and A64 share
* neither encodings nor a register model - exactly as x86 and x86-64 are
* separate modules.
*
*   Every A32 instruction carries a 4-bit condition in bits [31:28]; these
* emitters use AL (always) except b.cond. Data-processing immediate forms take
* an ARM 'modified immediate' (8-bit value rotated right by an even amount) and
* return -1 for a constant that cannot be so expressed; emit_mov_imm32 loads
* any 32-bit constant via movw/movt. Base opcodes cross-checked against
* llvm-mc -show-encoding.
*
*   Registers are R0-R15; aliases SP = R13, LR = R14, PC = R15.
*
*   NAMING CONVENTION:
*     D_JIT_ARM_REG_[NAME] - a register operand number (0-15)
*     D_JIT_ARM_CC_[COND]  - a condition code (0-15) for b.cond
*     D_JIT_ARM_OP_[NAME]  - a 32-bit base opcode (fields zeroed, cond = AL)
*     d_jit_arm_emit_*     - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_arm_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_ARM (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_arm.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MODULE MARKER
    -------------
2.  REGISTER OPERAND NUMBERS
    ------------------------
3.  CONDITION CODES
    ---------------
4.  FIELD POSITIONS
    ---------------
5.  BASE OPCODES
    ------------
6.  INSTRUCTION EMITTERS
    --------------------
    1.  No-op and moves
    2.  Arithmetic and logic (register)
    3.  Arithmetic (modified immediate)
    4.  Load / store (immediate offset)
    5.  Stack (register-list)
    6.  Branches (targets are dj_jit_label; see jit.h)
    7.  Diagnostics
*/

#ifndef DJINTERP_C_JIT_ARM_H
#define DJINTERP_C_JIT_ARM_H 1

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
// D_JIT_ARM_ENCODING
//   feature: 1, indicating the A32 (ARM) encoder is available.
#ifndef D_JIT_ARM_ENCODING
    #define D_JIT_ARM_ENCODING 1
#endif  // D_JIT_ARM_ENCODING


//==============================================================================
// 2.  REGISTER OPERAND NUMBERS
//==============================================================================
//   R0-R15 are numbers 0-15. R13/R14/R15 have the usual aliases.

// D_JIT_ARM_REG_R0
//   constant: core register r0's number.
#define D_JIT_ARM_REG_R0       0

// D_JIT_ARM_REG_R1
//   constant: core register r1's number.
#define D_JIT_ARM_REG_R1       1

// D_JIT_ARM_REG_R2
//   constant: core register r2's number.
#define D_JIT_ARM_REG_R2       2

// D_JIT_ARM_REG_R3
//   constant: core register r3's number.
#define D_JIT_ARM_REG_R3       3

// D_JIT_ARM_REG_R4
//   constant: core register r4's number.
#define D_JIT_ARM_REG_R4       4

// D_JIT_ARM_REG_R5
//   constant: core register r5's number.
#define D_JIT_ARM_REG_R5       5

// D_JIT_ARM_REG_R6
//   constant: core register r6's number.
#define D_JIT_ARM_REG_R6       6

// D_JIT_ARM_REG_R7
//   constant: core register r7's number.
#define D_JIT_ARM_REG_R7       7

// D_JIT_ARM_REG_R8
//   constant: core register r8's number.
#define D_JIT_ARM_REG_R8       8

// D_JIT_ARM_REG_R9
//   constant: core register r9's number.
#define D_JIT_ARM_REG_R9       9

// D_JIT_ARM_REG_R10
//   constant: core register r10's number.
#define D_JIT_ARM_REG_R10      10

// D_JIT_ARM_REG_R11
//   constant: core register r11's number.
#define D_JIT_ARM_REG_R11      11

// D_JIT_ARM_REG_R12
//   constant: core register r12's number.
#define D_JIT_ARM_REG_R12      12

// D_JIT_ARM_REG_R13
//   constant: core register r13's number; also named D_JIT_ARM_REG_SP.
#define D_JIT_ARM_REG_R13      13

// D_JIT_ARM_REG_R14
//   constant: core register r14's number; also named D_JIT_ARM_REG_LR.
#define D_JIT_ARM_REG_R14      14

// D_JIT_ARM_REG_R15
//   constant: core register r15's number; also named D_JIT_ARM_REG_PC.
#define D_JIT_ARM_REG_R15      15

// D_JIT_ARM_REG_SP
//   constant: sp, the stack pointer: r13.
#define D_JIT_ARM_REG_SP      13

// D_JIT_ARM_REG_LR
//   constant: lr, the link register, a call's return address: r14.
#define D_JIT_ARM_REG_LR      14

// D_JIT_ARM_REG_PC
//   constant: pc, the program counter: r15.
#define D_JIT_ARM_REG_PC      15


//==============================================================================
// 3.  CONDITION CODES
//==============================================================================
//   The 4-bit condition field (bits [31:28]) for b.cond. AL is "always".

// D_JIT_ARM_CC_EQ
//   constant: equal.
#define D_JIT_ARM_CC_EQ     0x0
// D_JIT_ARM_CC_NE
//   constant: not equal.
#define D_JIT_ARM_CC_NE     0x1
// D_JIT_ARM_CC_CS
//   constant: carry set / unsigned higher or same (alias HS).
#define D_JIT_ARM_CC_CS     0x2
// D_JIT_ARM_CC_CC
//   constant: carry clear / unsigned lower (alias LO).
#define D_JIT_ARM_CC_CC     0x3
// D_JIT_ARM_CC_MI
//   constant: minus / negative.
#define D_JIT_ARM_CC_MI     0x4
// D_JIT_ARM_CC_PL
//   constant: plus / non-negative.
#define D_JIT_ARM_CC_PL     0x5
// D_JIT_ARM_CC_VS
//   constant: overflow set.
#define D_JIT_ARM_CC_VS     0x6
// D_JIT_ARM_CC_VC
//   constant: overflow clear.
#define D_JIT_ARM_CC_VC     0x7
// D_JIT_ARM_CC_HI
//   constant: unsigned higher.
#define D_JIT_ARM_CC_HI     0x8
// D_JIT_ARM_CC_LS
//   constant: unsigned lower or same.
#define D_JIT_ARM_CC_LS     0x9
// D_JIT_ARM_CC_GE
//   constant: signed greater or equal.
#define D_JIT_ARM_CC_GE     0xA
// D_JIT_ARM_CC_LT
//   constant: signed less than.
#define D_JIT_ARM_CC_LT     0xB
// D_JIT_ARM_CC_GT
//   constant: signed greater than.
#define D_JIT_ARM_CC_GT     0xC
// D_JIT_ARM_CC_LE
//   constant: signed less or equal.
#define D_JIT_ARM_CC_LE     0xD
// D_JIT_ARM_CC_AL
//   constant: always.
#define D_JIT_ARM_CC_AL     0xE

// D_JIT_ARM_CC_HS
//   constant: the condition code of unsigned higher or same (C set).
#define D_JIT_ARM_CC_HS      D_JIT_ARM_CC_CS

// D_JIT_ARM_CC_LO
//   constant: the condition code of unsigned lower (C clear).
#define D_JIT_ARM_CC_LO      D_JIT_ARM_CC_CC


//==============================================================================
// 4.  FIELD POSITIONS
//==============================================================================
// D_JIT_ARM_RD_SHIFT
//   constant: destination register Rd (data-processing), bits [15:12].
#define D_JIT_ARM_RD_SHIFT   12

// D_JIT_ARM_RN_SHIFT
//   constant: first source / base register Rn, bits [19:16].
#define D_JIT_ARM_RN_SHIFT   16

// D_JIT_ARM_RM_SHIFT
//   constant: second source register Rm, bits [3:0].
#define D_JIT_ARM_RM_SHIFT   0

// D_JIT_ARM_COND_SHIFT
//   constant: condition field, bits [31:28].
#define D_JIT_ARM_COND_SHIFT 28


//==============================================================================
// 5.  BASE OPCODES
//==============================================================================
//   Complete 32-bit words (cond = AL, operand fields zero); emitters OR the
// register and immediate fields in. Verified encodings.

// D_JIT_ARM_OP_MOV_REG
//   constant: mov Rd, Rm.
#define D_JIT_ARM_OP_MOV_REG 0xE1A00000

// D_JIT_ARM_OP_MOV_IMM
//   constant: mov Rd, #modified_imm.
#define D_JIT_ARM_OP_MOV_IMM 0xE3A00000

// D_JIT_ARM_OP_MOVW
//   constant: movw Rd, #imm16  (imm4:imm12; zero-extends).
#define D_JIT_ARM_OP_MOVW    0xE3000000

// D_JIT_ARM_OP_MOVT
//   constant: movt Rd, #imm16  (sets top halfword).
#define D_JIT_ARM_OP_MOVT    0xE3400000

// D_JIT_ARM_OP_ADD_REG
//   constant: add Rd, Rn, Rm.
#define D_JIT_ARM_OP_ADD_REG 0xE0800000

// D_JIT_ARM_OP_SUB_REG
//   constant: sub Rd, Rn, Rm.
#define D_JIT_ARM_OP_SUB_REG 0xE0400000

// D_JIT_ARM_OP_AND_REG
//   constant: and Rd, Rn, Rm.
#define D_JIT_ARM_OP_AND_REG 0xE0000000

// D_JIT_ARM_OP_ORR_REG
//   constant: orr Rd, Rn, Rm.
#define D_JIT_ARM_OP_ORR_REG 0xE1800000

// D_JIT_ARM_OP_EOR_REG
//   constant: eor Rd, Rn, Rm.
#define D_JIT_ARM_OP_EOR_REG 0xE0200000

// D_JIT_ARM_OP_ADD_IMM
//   constant: add Rd, Rn, #modified_imm.
#define D_JIT_ARM_OP_ADD_IMM 0xE2800000

// D_JIT_ARM_OP_SUB_IMM
//   constant: sub Rd, Rn, #modified_imm.
#define D_JIT_ARM_OP_SUB_IMM 0xE2400000

// D_JIT_ARM_OP_CMP_REG
//   constant: cmp Rn, Rm (sets flags; Rd = 0).
#define D_JIT_ARM_OP_CMP_REG 0xE1500000

// D_JIT_ARM_OP_CMP_IMM
//   constant: cmp Rn, #modified_imm.
#define D_JIT_ARM_OP_CMP_IMM 0xE3500000

// D_JIT_ARM_OP_MUL
//   constant: mul Rd, Rn, Rm (Rd[19:16], Rn[3:0], Rm[11:8]).
#define D_JIT_ARM_OP_MUL     0xE0000090

// D_JIT_ARM_OP_LDR_IMM
//   constant: ldr Rt, [Rn, #imm12]  (P=1, U=1, add offset).
#define D_JIT_ARM_OP_LDR_IMM 0xE5900000

// D_JIT_ARM_OP_STR_IMM
//   constant: str Rt, [Rn, #imm12].
#define D_JIT_ARM_OP_STR_IMM 0xE5800000

// D_JIT_ARM_OP_B
//   constant: b label   (imm24, offset from PC+8 /4).
#define D_JIT_ARM_OP_B       0xEA000000

// D_JIT_ARM_OP_BL
//   constant: bl label  (imm24).
#define D_JIT_ARM_OP_BL      0xEB000000

// D_JIT_ARM_OP_B_COND
//   constant: b.cond: OR the condition into bits [31:28].
#define D_JIT_ARM_OP_B_COND  0x0A000000

// D_JIT_ARM_OP_BX
//   constant: bx Rm     (branch/exchange; bx lr returns).
#define D_JIT_ARM_OP_BX      0xE12FFF10

// D_JIT_ARM_OP_NOP
//   constant: nop (hint).
#define D_JIT_ARM_OP_NOP     0xE320F000

// D_JIT_ARM_OP_PUSH
//   constant: push {list} (stmdb sp!, register bitmask [15:0]).
#define D_JIT_ARM_OP_PUSH    0xE92D0000

// D_JIT_ARM_OP_POP
//   constant: pop  {list} (ldmia sp!, register bitmask [15:0]).
#define D_JIT_ARM_OP_POP     0xE8BD0000


//==============================================================================
// 6.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands into the base opcode and emits the 32-bit word.
// Register arguments are D_JIT_ARM_REG_* numbers; branch targets are
// dj_jit_label (see jit.h). Each returns 0 on success, -1 on an emit,
// range/alignment, or non-encodable-immediate error.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 6.1    No-op and moves
//------------------------------------------------------------------------------
/**
 * @brief Emits nop.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_nop(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits mov Rd, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_mov_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rm
);

/**
 * @brief Emits mov Rd, #_imm when _imm is an ARM modified immediate; otherwise.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return -1 (use d_jit_arm_emit_mov_imm32).
 */
D_NODISCARD
int
d_jit_arm_emit_mov_imm(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm
);

/**
 * @brief Loads any 32-bit constant into Rd - movw the low halfword, then movt
 *        the high halfword when it is non-zero (1-2 instructions).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_mov_imm32(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm
);

/**
 * @brief Emits movw Rd, #_imm16 (zero-extends into Rd).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 15.
 * @param[in]     _imm16  the 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_movw(
    dj_jit_buffer* _buf,
    int            _rd,
    uint16_t       _imm16
);

/**
 * @brief Emits movt Rd, #_imm16 (sets the top halfword of Rd).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 15.
 * @param[in]     _imm16  the 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_movt(
    dj_jit_buffer* _buf,
    int            _rd,
    uint16_t       _imm16
);

// 6.2    Arithmetic and logic (register)
//------------------------------------------------------------------------------
/**
 * @brief Emits add Rd, Rn, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_add_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
);

/**
 * @brief Emits sub Rd, Rn, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_sub_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
);

/**
 * @brief Emits and Rd, Rn, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_and_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
);

/**
 * @brief Emits orr Rd, Rn, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_orr_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
);

/**
 * @brief Emits eor Rd, Rn, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_eor_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
);

/**
 * @brief Emits mul Rd, Rn, Rm (Rd = Rn * Rm).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_mul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
);

/**
 * @brief Emits cmp Rn, Rm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_cmp_reg(
    dj_jit_buffer* _buf,
    int            _rn,
    int            _rm
);

// 6.3    Arithmetic (modified immediate)
//------------------------------------------------------------------------------
/**
 * @brief Emits add Rd, Rn, #_imm (modified immediate; -1 if not encodable).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_add_imm(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    uint32_t       _imm
);

/**
 * @brief Emits sub Rd, Rn, #_imm (modified immediate; -1 if not encodable).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 15.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_sub_imm(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    uint32_t       _imm
);

/**
 * @brief Emits cmp Rn, #_imm (modified immediate; -1 if not encodable).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rn   the rn register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_cmp_imm(
    dj_jit_buffer* _buf,
    int            _rn,
    uint32_t       _imm
);

// 6.4    Load / store (immediate offset)
//------------------------------------------------------------------------------
/**
 * @brief Emits ldr Rt, [Rn, #_offset].
 *
 * @note _offset is a byte offset, 0-4095.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rt      the rt register, 0 to 15.
 * @param[in]     _rn      the rn register, 0 to 15.
 * @param[in]     _offset  the byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_ldr(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rn,
    uint32_t       _offset
);

/**
 * @brief Emits str Rt, [Rn, #_offset].
 *
 * @note _offset is a byte offset, 0-4095.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rt      the rt register, 0 to 15.
 * @param[in]     _rn      the rn register, 0 to 15.
 * @param[in]     _offset  the byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_str(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rn,
    uint32_t       _offset
);

// 6.5    Stack (register-list)
//------------------------------------------------------------------------------
/**
 * @brief Emits push {list} - _reglist is a 16-bit mask (bit r selects Rr).
 *
 * @param[in,out] _buf      the buffer the instruction is appended to.
 * @param[in]     _reglist  the registers, a 16-bit mask whose bit N selects rN.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_push(
    dj_jit_buffer* _buf,
    unsigned       _reglist
);

/**
 * @brief Emits pop {list} - _reglist is a 16-bit mask (bit r selects Rr).
 *
 * @param[in,out] _buf      the buffer the instruction is appended to.
 * @param[in]     _reglist  the registers, a 16-bit mask whose bit N selects rN.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_pop(
    dj_jit_buffer* _buf,
    unsigned       _reglist
);

// 6.6    Branches (targets are dj_jit_label; see jit.h)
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
d_jit_arm_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bl _target - branch with link (call).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_arm_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits b.cond _target.
 *
 * @note _cc is a D_JIT_ARM_CC_* value.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _cc      the condition, a D_JIT_ARM_CC_* value.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_arm_emit_b_cond(
    dj_jit_buffer* _buf,
    int            _cc,
    dj_jit_label*  _target
);

/**
 * @brief Emits bx Rm - branch/exchange; bx LR is the standard return.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the rm register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm_emit_bx(
    dj_jit_buffer* _buf,
    int            _rm
);

// 6.7    Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @note SP/LR/PC print as r13/r14/r15.
 *
 * @param[in] _reg  the reg register, 0 to 15.
 * @return the name "r0".."r15" (or "?").
 */
const char*
d_jit_arm_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_ARM_H
