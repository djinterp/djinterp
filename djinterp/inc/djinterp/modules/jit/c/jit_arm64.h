/*******************************************************************************
* djinterp [jit]                                                     jit_arm64.h
*
* djinterp AArch64 (ARM64) JIT encoder (fixed-width A64 instructions):
*   The 64-bit ARM half of the djinterp JIT. AArch64 instructions are all one
* 32-bit little-endian word, so there is no ModR/M layer: each emitter packs
* register and immediate fields into a base opcode and emits the word with
* d_jit_emit_u32. This module is entirely separate from the 32-bit ARM encoder
* (jit_arm.h) - the A64 and A32 instruction sets share neither encodings nor a
* register model - exactly as x86 and x86-64 are separate modules.
*
*   Operations are 64-bit (X registers). The 32-bit (W) variants differ only
* only by clearing the sf bit (31), and are not exposed here. Each opcode
* below was cross-checked against llvm-mc -show-encoding.
*
*   Register numbers are 0-30 for X0-X30; number 31 is SP or the zero register
* XZR by instruction (SP in add/sub-immediate and load/store base positions,
* XZR elsewhere). Aliases: FP = X29, LR = X30.
*
*   NAMING CONVENTION:
*     D_JIT_ARM64_REG_[NAME] - a register operand number (0-31)
*     D_JIT_ARM64_CC_[COND]  - a condition code (0-15) for B.cond
*     D_JIT_ARM64_OP_[NAME]  - a 32-bit base opcode (fields zeroed)
*     D_JIT_ARM64_*_SHIFT    - the bit position of a register/immediate field
*     d_jit_arm64_emit_*     - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_arm64_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_ARM64 (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_arm64.h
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
    1.  No-op and register move
    2.  Move-wide immediates
    3.  Arithmetic and logic (register)
    4.  Arithmetic (immediate)
    5.  Load / store (unsigned scaled offset)
    6.  Branches (targets are dj_jit_label; see jit.h)
    7.  Returns and indirect branches
    8.  Diagnostics
*/

#ifndef DJINTERP_C_JIT_ARM64_H
#define DJINTERP_C_JIT_ARM64_H 1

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
// D_JIT_ARM64_ENCODING
//   feature: 1, indicating the AArch64 encoder is available.
#ifndef D_JIT_ARM64_ENCODING
    #define D_JIT_ARM64_ENCODING 1
#endif  // D_JIT_ARM64_ENCODING


//==============================================================================
// 2.  REGISTER OPERAND NUMBERS
//==============================================================================
//   X0-X30 are numbers 0-30. Number 31 encodes SP in add/sub-immediate and
// load/store base positions, and the zero register XZR everywhere else; both
// spellings are provided for readable call sites.

// D_JIT_ARM64_REG_X0
//   constant: general-purpose register x0's number; the 32-bit forms name it
// w0.
#define D_JIT_ARM64_REG_X0      0

// D_JIT_ARM64_REG_X1
//   constant: general-purpose register x1's number; the 32-bit forms name it
// w1.
#define D_JIT_ARM64_REG_X1      1

// D_JIT_ARM64_REG_X2
//   constant: general-purpose register x2's number; the 32-bit forms name it
// w2.
#define D_JIT_ARM64_REG_X2      2

// D_JIT_ARM64_REG_X3
//   constant: general-purpose register x3's number; the 32-bit forms name it
// w3.
#define D_JIT_ARM64_REG_X3      3

// D_JIT_ARM64_REG_X4
//   constant: general-purpose register x4's number; the 32-bit forms name it
// w4.
#define D_JIT_ARM64_REG_X4      4

// D_JIT_ARM64_REG_X5
//   constant: general-purpose register x5's number; the 32-bit forms name it
// w5.
#define D_JIT_ARM64_REG_X5      5

// D_JIT_ARM64_REG_X6
//   constant: general-purpose register x6's number; the 32-bit forms name it
// w6.
#define D_JIT_ARM64_REG_X6      6

// D_JIT_ARM64_REG_X7
//   constant: general-purpose register x7's number; the 32-bit forms name it
// w7.
#define D_JIT_ARM64_REG_X7      7

// D_JIT_ARM64_REG_X8
//   constant: general-purpose register x8's number; the 32-bit forms name it
// w8.
#define D_JIT_ARM64_REG_X8      8

// D_JIT_ARM64_REG_X9
//   constant: general-purpose register x9's number; the 32-bit forms name it
// w9.
#define D_JIT_ARM64_REG_X9      9

// D_JIT_ARM64_REG_X10
//   constant: general-purpose register x10's number; the 32-bit forms name it
// w10.
#define D_JIT_ARM64_REG_X10     10

// D_JIT_ARM64_REG_X11
//   constant: general-purpose register x11's number; the 32-bit forms name it
// w11.
#define D_JIT_ARM64_REG_X11     11

// D_JIT_ARM64_REG_X12
//   constant: general-purpose register x12's number; the 32-bit forms name it
// w12.
#define D_JIT_ARM64_REG_X12     12

// D_JIT_ARM64_REG_X13
//   constant: general-purpose register x13's number; the 32-bit forms name it
// w13.
#define D_JIT_ARM64_REG_X13     13

// D_JIT_ARM64_REG_X14
//   constant: general-purpose register x14's number; the 32-bit forms name it
// w14.
#define D_JIT_ARM64_REG_X14     14

// D_JIT_ARM64_REG_X15
//   constant: general-purpose register x15's number; the 32-bit forms name it
// w15.
#define D_JIT_ARM64_REG_X15     15

// D_JIT_ARM64_REG_X16
//   constant: general-purpose register x16's number; the 32-bit forms name it
// w16.
#define D_JIT_ARM64_REG_X16     16

// D_JIT_ARM64_REG_X17
//   constant: general-purpose register x17's number; the 32-bit forms name it
// w17.
#define D_JIT_ARM64_REG_X17     17

// D_JIT_ARM64_REG_X18
//   constant: general-purpose register x18's number; the 32-bit forms name it
// w18.
#define D_JIT_ARM64_REG_X18     18

// D_JIT_ARM64_REG_X19
//   constant: general-purpose register x19's number; the 32-bit forms name it
// w19.
#define D_JIT_ARM64_REG_X19     19

// D_JIT_ARM64_REG_X20
//   constant: general-purpose register x20's number; the 32-bit forms name it
// w20.
#define D_JIT_ARM64_REG_X20     20

// D_JIT_ARM64_REG_X21
//   constant: general-purpose register x21's number; the 32-bit forms name it
// w21.
#define D_JIT_ARM64_REG_X21     21

// D_JIT_ARM64_REG_X22
//   constant: general-purpose register x22's number; the 32-bit forms name it
// w22.
#define D_JIT_ARM64_REG_X22     22

// D_JIT_ARM64_REG_X23
//   constant: general-purpose register x23's number; the 32-bit forms name it
// w23.
#define D_JIT_ARM64_REG_X23     23

// D_JIT_ARM64_REG_X24
//   constant: general-purpose register x24's number; the 32-bit forms name it
// w24.
#define D_JIT_ARM64_REG_X24     24

// D_JIT_ARM64_REG_X25
//   constant: general-purpose register x25's number; the 32-bit forms name it
// w25.
#define D_JIT_ARM64_REG_X25     25

// D_JIT_ARM64_REG_X26
//   constant: general-purpose register x26's number; the 32-bit forms name it
// w26.
#define D_JIT_ARM64_REG_X26     26

// D_JIT_ARM64_REG_X27
//   constant: general-purpose register x27's number; the 32-bit forms name it
// w27.
#define D_JIT_ARM64_REG_X27     27

// D_JIT_ARM64_REG_X28
//   constant: general-purpose register x28's number; the 32-bit forms name it
// w28.
#define D_JIT_ARM64_REG_X28     28

// D_JIT_ARM64_REG_X29
//   constant: general-purpose register x29's number; the 32-bit forms name it
// w29; also named D_JIT_ARM64_REG_FP.
#define D_JIT_ARM64_REG_X29     29

// D_JIT_ARM64_REG_X30
//   constant: general-purpose register x30's number; the 32-bit forms name it
// w30; also named D_JIT_ARM64_REG_LR.
#define D_JIT_ARM64_REG_X30     30

// D_JIT_ARM64_REG_SP
//   constant: sp, the stack pointer, which register 31 names in the forms that
// take it.
#define D_JIT_ARM64_REG_SP     31

// D_JIT_ARM64_REG_XZR
//   constant: xzr, the zero register, which register 31 names in the other
// forms.
#define D_JIT_ARM64_REG_XZR    31

// D_JIT_ARM64_REG_FP
//   constant: fp, the frame pointer: x29.
#define D_JIT_ARM64_REG_FP     29

// D_JIT_ARM64_REG_LR
//   constant: lr, the link register, a call's return address: x30.
#define D_JIT_ARM64_REG_LR     30


//==============================================================================
// 3.  CONDITION CODES
//==============================================================================
//   The 4-bit condition field for B.cond (and the basis of the ARM condition
// system generally). AL is "always".

// D_JIT_ARM64_CC_EQ
//   constant: equal (Z=1).
#define D_JIT_ARM64_CC_EQ     0x0
// D_JIT_ARM64_CC_NE
//   constant: not equal (Z=0).
#define D_JIT_ARM64_CC_NE     0x1
// D_JIT_ARM64_CC_CS
//   constant: carry set / unsigned higher or same (alias HS).
#define D_JIT_ARM64_CC_CS     0x2
// D_JIT_ARM64_CC_CC
//   constant: carry clear / unsigned lower (alias LO).
#define D_JIT_ARM64_CC_CC     0x3
// D_JIT_ARM64_CC_MI
//   constant: minus / negative (N=1).
#define D_JIT_ARM64_CC_MI     0x4
// D_JIT_ARM64_CC_PL
//   constant: plus / non-negative (N=0).
#define D_JIT_ARM64_CC_PL     0x5
// D_JIT_ARM64_CC_VS
//   constant: overflow set (V=1).
#define D_JIT_ARM64_CC_VS     0x6
// D_JIT_ARM64_CC_VC
//   constant: overflow clear (V=0).
#define D_JIT_ARM64_CC_VC     0x7
// D_JIT_ARM64_CC_HI
//   constant: unsigned higher.
#define D_JIT_ARM64_CC_HI     0x8
// D_JIT_ARM64_CC_LS
//   constant: unsigned lower or same.
#define D_JIT_ARM64_CC_LS     0x9
// D_JIT_ARM64_CC_GE
//   constant: signed greater or equal.
#define D_JIT_ARM64_CC_GE     0xA
// D_JIT_ARM64_CC_LT
//   constant: signed less than.
#define D_JIT_ARM64_CC_LT     0xB
// D_JIT_ARM64_CC_GT
//   constant: signed greater than.
#define D_JIT_ARM64_CC_GT     0xC
// D_JIT_ARM64_CC_LE
//   constant: signed less or equal.
#define D_JIT_ARM64_CC_LE     0xD
// D_JIT_ARM64_CC_AL
//   constant: always.
#define D_JIT_ARM64_CC_AL     0xE
// aliases

// D_JIT_ARM64_CC_HS
//   constant: the condition code of unsigned higher or same (C set).
#define D_JIT_ARM64_CC_HS     D_JIT_ARM64_CC_CS

// D_JIT_ARM64_CC_LO
//   constant: the condition code of unsigned lower (C clear).
#define D_JIT_ARM64_CC_LO     D_JIT_ARM64_CC_CC


//==============================================================================
// 4.  FIELD POSITIONS
//==============================================================================
//   Common field bit positions shared across the A64 formats used here.

// D_JIT_ARM64_RD_SHIFT
//   constant: destination register Rd, bits [4:0].
#define D_JIT_ARM64_RD_SHIFT    0

// D_JIT_ARM64_RN_SHIFT
//   constant: first source / base register Rn, bits [9:5].
#define D_JIT_ARM64_RN_SHIFT    5

// D_JIT_ARM64_RM_SHIFT
//   constant: second source register Rm, bits [20:16].
#define D_JIT_ARM64_RM_SHIFT    16

// D_JIT_ARM64_IMM12_SHIFT
//   constant: 12-bit immediate (add/sub, scaled ldr/str), bits [21:10].
#define D_JIT_ARM64_IMM12_SHIFT 10

// D_JIT_ARM64_IMM16_SHIFT
//   constant: 16-bit immediate (movz/movk/movn), bits [20:5].
#define D_JIT_ARM64_IMM16_SHIFT 5

// D_JIT_ARM64_HW_SHIFT
//   constant: move-wide halfword-shift selector hw, bits [22:21].
#define D_JIT_ARM64_HW_SHIFT    21

// D_JIT_ARM64_IMM19_SHIFT
//   constant: 19-bit branch offset (B.cond/CBZ), bits [23:5].
#define D_JIT_ARM64_IMM19_SHIFT 5

// D_JIT_ARM64_SHIFT12_BIT
//   constant: the add/sub-immediate 'LSL #12' flag, bit 22.
#define D_JIT_ARM64_SHIFT12_BIT   0x00400000


//==============================================================================
// 5.  BASE OPCODES
//==============================================================================
//   Each is a complete 32-bit instruction word with all operand fields zero;
// the emitters OR the register and immediate fields in. Verified encodings.

// D_JIT_ARM64_OP_NOP
//   constant: nop.
#define D_JIT_ARM64_OP_NOP      0xD503201F

// D_JIT_ARM64_OP_MOVZ
//   constant: movz Xd, #imm16, lsl #(hw*16)  - zero other bits.
#define D_JIT_ARM64_OP_MOVZ     0xD2800000

// D_JIT_ARM64_OP_MOVK
//   constant: movk Xd, #imm16, lsl #(hw*16)  - keep other bits.
#define D_JIT_ARM64_OP_MOVK     0xF2800000

// D_JIT_ARM64_OP_MOVN
//   constant: movn Xd, #imm16, lsl #(hw*16)  - move NOT.
#define D_JIT_ARM64_OP_MOVN     0x92800000

// D_JIT_ARM64_OP_ADD_REG
//   constant: add  Xd, Xn, Xm.
#define D_JIT_ARM64_OP_ADD_REG  0x8B000000

// D_JIT_ARM64_OP_SUB_REG
//   constant: sub  Xd, Xn, Xm.
#define D_JIT_ARM64_OP_SUB_REG  0xCB000000

// D_JIT_ARM64_OP_SUBS_REG
//   constant: subs Xd, Xn, Xm (sets flags; CMP is Rd=XZR).
#define D_JIT_ARM64_OP_SUBS_REG 0xEB000000

// D_JIT_ARM64_OP_AND_REG
//   constant: and  Xd, Xn, Xm.
#define D_JIT_ARM64_OP_AND_REG  0x8A000000

// D_JIT_ARM64_OP_ORR_REG
//   constant: orr  Xd, Xn, Xm (MOV Xd,Xm is orr Xd,XZR,Xm).
#define D_JIT_ARM64_OP_ORR_REG  0xAA000000

// D_JIT_ARM64_OP_EOR_REG
//   constant: eor  Xd, Xn, Xm.
#define D_JIT_ARM64_OP_EOR_REG  0xCA000000

// D_JIT_ARM64_OP_MUL
//   constant: mul  Xd, Xn, Xm (madd with Ra = XZR).
#define D_JIT_ARM64_OP_MUL      0x9B007C00

// D_JIT_ARM64_OP_ADD_IMM
//   constant: add  Xd, Xn, #imm12 (optional LSL #12).
#define D_JIT_ARM64_OP_ADD_IMM  0x91000000

// D_JIT_ARM64_OP_SUB_IMM
//   constant: sub  Xd, Xn, #imm12 (optional LSL #12).
#define D_JIT_ARM64_OP_SUB_IMM  0xD1000000

// D_JIT_ARM64_OP_SUBS_IMM
//   constant: subs Xd, Xn, #imm12 (sets flags; CMP is Rd=XZR).
#define D_JIT_ARM64_OP_SUBS_IMM 0xF1000000

// D_JIT_ARM64_OP_LDR_IMM
//   constant: ldr  Xt, [Xn, #imm12*8] (unsigned scaled offset).
#define D_JIT_ARM64_OP_LDR_IMM  0xF9400000

// D_JIT_ARM64_OP_STR_IMM
//   constant: str  Xt, [Xn, #imm12*8] (unsigned scaled offset).
#define D_JIT_ARM64_OP_STR_IMM  0xF9000000

// D_JIT_ARM64_OP_B
//   constant: b    label (imm26, offset from this instruction /4).
#define D_JIT_ARM64_OP_B        0x14000000

// D_JIT_ARM64_OP_BL
//   constant: bl   label (imm26).
#define D_JIT_ARM64_OP_BL       0x94000000

// D_JIT_ARM64_OP_B_COND
//   constant: b.cond label (imm19 at [23:5], cond at [3:0]).
#define D_JIT_ARM64_OP_B_COND   0x54000000

// D_JIT_ARM64_OP_CBZ
//   constant: cbz  Xt, label (imm19 at [23:5], Rt at [4:0]).
#define D_JIT_ARM64_OP_CBZ      0xB4000000

// D_JIT_ARM64_OP_CBNZ
//   constant: cbnz Xt, label (imm19 at [23:5], Rt at [4:0]).
#define D_JIT_ARM64_OP_CBNZ     0xB5000000

// D_JIT_ARM64_OP_RET
//   constant: ret  Xn (Rn at [9:5]; RET alone is Xn = X30).
#define D_JIT_ARM64_OP_RET      0xD65F0000

// D_JIT_ARM64_OP_BR
//   constant: br   Xn (indirect branch).
#define D_JIT_ARM64_OP_BR       0xD61F0000

// D_JIT_ARM64_OP_BLR
//   constant: blr  Xn (indirect call).
#define D_JIT_ARM64_OP_BLR      0xD63F0000


//==============================================================================
// 6.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands into the base opcode and emits the 32-bit word.
// Register arguments are D_JIT_ARM64_REG_* numbers; branch targets are
// dj_jit_label (see jit.h). Each returns 0 on success, -1 on an emit or
// range/alignment error.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 6.1    No-op and register move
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
d_jit_arm64_emit_nop(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits mov Xd, Xm (orr Xd, XZR, Xm).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_mov_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xm
);

// 6.2    Move-wide immediates
//------------------------------------------------------------------------------
/**
 * @brief Emits movz Xd, #_imm16, lsl #_shift.
 *
 * @note _shift must be 0, 16, 32, or 48.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xd     the xd register, 0 to 31.
 * @param[in]     _imm16  the 16-bit immediate.
 * @param[in]     _shift  the shift of the halfword: 0, 16, 32 or 48.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_movz(
    dj_jit_buffer* _buf,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
);

/**
 * @brief Emits movk Xd, #_imm16, lsl #_shift.
 *
 * @note _shift must be 0, 16, 32, or 48.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xd     the xd register, 0 to 31.
 * @param[in]     _imm16  the 16-bit immediate.
 * @param[in]     _shift  the shift of the halfword: 0, 16, 32 or 48.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_movk(
    dj_jit_buffer* _buf,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
);

/**
 * @brief Emits movn Xd, #_imm16, lsl #_shift.
 *
 * @note _shift must be 0, 16, 32, or 48.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xd     the xd register, 0 to 31.
 * @param[in]     _imm16  the 16-bit immediate.
 * @param[in]     _shift  the shift of the halfword: 0, 16, 32 or 48.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_movn(
    dj_jit_buffer* _buf,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
);

/**
 * @brief Loads an arbitrary 64-bit constant into Xd, as a movz followed by movk
 *        for each remaining non-zero 16-bit halfword (1-4 instructions).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xd     the xd register, 0 to 31.
 * @param[in]     _value  the 64-bit value.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_mov_imm(
    dj_jit_buffer* _buf,
    int            _xd,
    uint64_t       _value
);

// 6.3    Arithmetic and logic (register)
//------------------------------------------------------------------------------
/**
 * @brief Emits add Xd, Xn, Xm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_add_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
);

/**
 * @brief Emits sub Xd, Xn, Xm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_sub_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
);

/**
 * @brief Emits and Xd, Xn, Xm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_and_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
);

/**
 * @brief Emits orr Xd, Xn, Xm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_orr_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
);

/**
 * @brief Emits eor Xd, Xn, Xm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_eor_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
);

/**
 * @brief Emits mul Xd, Xn, Xm.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xd   the xd register, 0 to 31.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_mul(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
);

/**
 * @brief Emits cmp Xn, Xm (subs XZR, Xn, Xm).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @param[in]     _xm   the xm register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_cmp_reg(
    dj_jit_buffer* _buf,
    int            _xn,
    int            _xm
);

// 6.4    Arithmetic (immediate)
//------------------------------------------------------------------------------
/**
 * @brief Emits add Xd, Xn, #_imm12.
 *
 * @note _imm12 is 0-4095; _lsl12 != 0 shifts it left by 12.
 * @note Use REG_SP for Xd/Xn to address the stack pointer.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xd     the xd register, 0 to 31.
 * @param[in]     _xn     the xn register, 0 to 31.
 * @param[in]     _imm12  the 12-bit immediate, 0 to 4095.
 * @param[in]     _lsl12  nonzero to shift the immediate left by 12.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_add_imm(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
);

/**
 * @brief Emits sub Xd, Xn, #_imm12.
 *
 * @note _imm12 is 0-4095; _lsl12 != 0 shifts it left by 12.
 * @note Use REG_SP for Xd/Xn to address the stack pointer.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xd     the xd register, 0 to 31.
 * @param[in]     _xn     the xn register, 0 to 31.
 * @param[in]     _imm12  the 12-bit immediate, 0 to 4095.
 * @param[in]     _lsl12  nonzero to shift the immediate left by 12.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_sub_imm(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
);

/**
 * @brief Emits cmp Xn, #_imm12 (subs XZR, Xn, #_imm12).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _xn     the xn register, 0 to 31.
 * @param[in]     _imm12  the 12-bit immediate, 0 to 4095.
 * @param[in]     _lsl12  nonzero to shift the immediate left by 12.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_cmp_imm(
    dj_jit_buffer* _buf,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
);

// 6.5    Load / store (unsigned scaled offset)
//------------------------------------------------------------------------------
/**
 * @brief Emits ldr Xt, [Xn, #_offset].
 *
 * @note _offset is a byte offset and must be a multiple of 8 in the range
 *       0-32760.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _xt      the xt register, 0 to 31.
 * @param[in]     _xn      the xn register, 0 to 31.
 * @param[in]     _offset  the byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_ldr(
    dj_jit_buffer* _buf,
    int            _xt,
    int            _xn,
    uint32_t       _offset
);

/**
 * @brief Emits str Xt, [Xn, #_offset].
 *
 * @note _offset is a byte offset and must be a multiple of 8 in the range
 *       0-32760.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _xt      the xt register, 0 to 31.
 * @param[in]     _xn      the xn register, 0 to 31.
 * @param[in]     _offset  the byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_str(
    dj_jit_buffer* _buf,
    int            _xt,
    int            _xn,
    uint32_t       _offset
);

// 6.6    Branches (targets are dj_jit_label; see jit.h)
//------------------------------------------------------------------------------
/**
 * @brief Emits b _target - unconditional branch (+/-128 MB).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_arm64_emit_b(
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
d_jit_arm64_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits b.cond _target (+/-1 MB).
 *
 * @note _cc is a D_JIT_ARM64_CC_* value.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _cc      the condition, a D_JIT_ARM64_CC_* value.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_arm64_emit_b_cond(
    dj_jit_buffer* _buf,
    int            _cc,
    dj_jit_label*  _target
);

/**
 * @brief Emits cbz Xt, _target - branch if Xt == 0 (+/-1 MB).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _xt      the xt register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_arm64_emit_cbz(
    dj_jit_buffer* _buf,
    int            _xt,
    dj_jit_label*  _target
);

/**
 * @brief Emits cbnz Xt, _target - branch if Xt != 0 (+/-1 MB).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _xt      the xt register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_arm64_emit_cbnz(
    dj_jit_buffer* _buf,
    int            _xt,
    dj_jit_label*  _target
);

// 6.7    Returns and indirect branches
//------------------------------------------------------------------------------
/**
 * @brief Emits ret (return to X30 / LR).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_ret(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits ret Xn (return to an explicit register).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_ret_reg(
    dj_jit_buffer* _buf,
    int            _xn
);

/**
 * @brief Emits br Xn - indirect branch.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_br(
    dj_jit_buffer* _buf,
    int            _xn
);

/**
 * @brief Emits blr Xn - indirect call.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _xn   the xn register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_arm64_emit_blr(
    dj_jit_buffer* _buf,
    int            _xn
);

// 6.8    Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the reg register, 0 to 31.
 * @return the name "x0".."x30", "sp", or "?" for a register number.
 */
const char*
d_jit_arm64_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_ARM64_H
