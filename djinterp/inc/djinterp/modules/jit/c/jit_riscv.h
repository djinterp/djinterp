/*******************************************************************************
* djinterp [jit]                                                     jit_riscv.h
*
* djinterp RISC-V (RV32I / RV64I) JIT encoder (fixed-width 32-bit words):
*   The RISC-V half of the djinterp JIT. Unlike x86/x86-64 or ARM A32/A64, the
* RV32I and RV64I base integer encodings are identical - the register width
* (XLEN) is not encoded in an instruction - so one module serves both, and
* RV64 differs only by adding instructions. The shared base ISA (plus the M-
* extension MUL) is in sections D-K; the RV64I-only instructions (word ops and
* the wider loads/stores) are isolated in section L and must not be emitted for
* an RV32 target. All base encodings were verified on both riscv32 and riscv64
* via llvm-mc; RV64-only ones on riscv64.
*
*   Six formats - R (reg,reg,reg), I (reg,reg,imm), S (store), B (branch), U
* (upper-immediate), J (jump) - are assembled internally from the opcode and
* funct fields. Immediates are sign-checked where the format bounds them.
* Branch and jump targets are dj_jit_label (see jit.h).
*
*   Registers are x0-x31; x0 is always zero. Standard ABI aliases (ra, sp, a0,
* t0, s0/fp, ...) are provided for readable call sites.
*
*   NAMING CONVENTION:
*     D_JIT_RISCV_REG_[NAME] - a register operand number (0-31)
*     D_JIT_RISCV_OP_[NAME]  - a 7-bit base opcode (the opcode field)
*     d_jit_riscv_emit_*     - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_riscv_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_RISCV32 or D_ENV_JIT_TARGET_RISCV64 (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_riscv.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MODULE MARKER
    -------------
2.  REGISTER OPERAND NUMBERS
    ------------------------
3.  BASE OPCODES
    ------------
4.  INSTRUCTION EMITTERS
    --------------------
    1.  Register-register ALU (R-type)
    2.  Register-immediate ALU (I-type)
    3.  Shift-immediate
    4.  Loads
    5.  Stores
    6.  Upper immediates (U-type)
    7.  Branches (+/-4 KB; targets are dj_jit_label, see jit.h)
    8.  Jumps
    9.  Pseudo-instructions
    10. RV64I-ONLY (do not emit for an RV32 target)
    11. Diagnostics
*/

#ifndef DJINTERP_C_JIT_RISCV_H
#define DJINTERP_C_JIT_RISCV_H 1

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
// D_JIT_RISCV_ENCODING
//   feature: 1, indicating the RISC-V encoder is available.
#ifndef D_JIT_RISCV_ENCODING
    #define D_JIT_RISCV_ENCODING 1
#endif  // D_JIT_RISCV_ENCODING


//==============================================================================
// 2.  REGISTER OPERAND NUMBERS
//==============================================================================
//   x0-x31 as numbers 0-31 (x0 reads as zero), with the standard integer ABI
// aliases. fp is an alias of s0 (x8).

// D_JIT_RISCV_REG_X0
//   constant: integer register x0's number; also named D_JIT_RISCV_REG_ZERO.
#define D_JIT_RISCV_REG_X0      0

// D_JIT_RISCV_REG_X1
//   constant: integer register x1's number; also named D_JIT_RISCV_REG_RA.
#define D_JIT_RISCV_REG_X1      1

// D_JIT_RISCV_REG_X2
//   constant: integer register x2's number; also named D_JIT_RISCV_REG_SP.
#define D_JIT_RISCV_REG_X2      2

// D_JIT_RISCV_REG_X3
//   constant: integer register x3's number; also named D_JIT_RISCV_REG_GP.
#define D_JIT_RISCV_REG_X3      3

// D_JIT_RISCV_REG_X4
//   constant: integer register x4's number; also named D_JIT_RISCV_REG_TP.
#define D_JIT_RISCV_REG_X4      4

// D_JIT_RISCV_REG_X5
//   constant: integer register x5's number; also named D_JIT_RISCV_REG_T0.
#define D_JIT_RISCV_REG_X5      5

// D_JIT_RISCV_REG_X6
//   constant: integer register x6's number; also named D_JIT_RISCV_REG_T1.
#define D_JIT_RISCV_REG_X6      6

// D_JIT_RISCV_REG_X7
//   constant: integer register x7's number; also named D_JIT_RISCV_REG_T2.
#define D_JIT_RISCV_REG_X7      7

// D_JIT_RISCV_REG_X8
//   constant: integer register x8's number; also named D_JIT_RISCV_REG_S0 and
// D_JIT_RISCV_REG_FP.
#define D_JIT_RISCV_REG_X8      8

// D_JIT_RISCV_REG_X9
//   constant: integer register x9's number; also named D_JIT_RISCV_REG_S1.
#define D_JIT_RISCV_REG_X9      9

// D_JIT_RISCV_REG_X10
//   constant: integer register x10's number; also named D_JIT_RISCV_REG_A0.
#define D_JIT_RISCV_REG_X10     10

// D_JIT_RISCV_REG_X11
//   constant: integer register x11's number; also named D_JIT_RISCV_REG_A1.
#define D_JIT_RISCV_REG_X11     11

// D_JIT_RISCV_REG_X12
//   constant: integer register x12's number; also named D_JIT_RISCV_REG_A2.
#define D_JIT_RISCV_REG_X12     12

// D_JIT_RISCV_REG_X13
//   constant: integer register x13's number; also named D_JIT_RISCV_REG_A3.
#define D_JIT_RISCV_REG_X13     13

// D_JIT_RISCV_REG_X14
//   constant: integer register x14's number; also named D_JIT_RISCV_REG_A4.
#define D_JIT_RISCV_REG_X14     14

// D_JIT_RISCV_REG_X15
//   constant: integer register x15's number; also named D_JIT_RISCV_REG_A5.
#define D_JIT_RISCV_REG_X15     15

// D_JIT_RISCV_REG_X16
//   constant: integer register x16's number; also named D_JIT_RISCV_REG_A6.
#define D_JIT_RISCV_REG_X16     16

// D_JIT_RISCV_REG_X17
//   constant: integer register x17's number; also named D_JIT_RISCV_REG_A7.
#define D_JIT_RISCV_REG_X17     17

// D_JIT_RISCV_REG_X18
//   constant: integer register x18's number; also named D_JIT_RISCV_REG_S2.
#define D_JIT_RISCV_REG_X18     18

// D_JIT_RISCV_REG_X19
//   constant: integer register x19's number; also named D_JIT_RISCV_REG_S3.
#define D_JIT_RISCV_REG_X19     19

// D_JIT_RISCV_REG_X20
//   constant: integer register x20's number; also named D_JIT_RISCV_REG_S4.
#define D_JIT_RISCV_REG_X20     20

// D_JIT_RISCV_REG_X21
//   constant: integer register x21's number; also named D_JIT_RISCV_REG_S5.
#define D_JIT_RISCV_REG_X21     21

// D_JIT_RISCV_REG_X22
//   constant: integer register x22's number; also named D_JIT_RISCV_REG_S6.
#define D_JIT_RISCV_REG_X22     22

// D_JIT_RISCV_REG_X23
//   constant: integer register x23's number; also named D_JIT_RISCV_REG_S7.
#define D_JIT_RISCV_REG_X23     23

// D_JIT_RISCV_REG_X24
//   constant: integer register x24's number; also named D_JIT_RISCV_REG_S8.
#define D_JIT_RISCV_REG_X24     24

// D_JIT_RISCV_REG_X25
//   constant: integer register x25's number; also named D_JIT_RISCV_REG_S9.
#define D_JIT_RISCV_REG_X25     25

// D_JIT_RISCV_REG_X26
//   constant: integer register x26's number; also named D_JIT_RISCV_REG_S10.
#define D_JIT_RISCV_REG_X26     26

// D_JIT_RISCV_REG_X27
//   constant: integer register x27's number; also named D_JIT_RISCV_REG_S11.
#define D_JIT_RISCV_REG_X27     27

// D_JIT_RISCV_REG_X28
//   constant: integer register x28's number; also named D_JIT_RISCV_REG_T3.
#define D_JIT_RISCV_REG_X28     28

// D_JIT_RISCV_REG_X29
//   constant: integer register x29's number; also named D_JIT_RISCV_REG_T4.
#define D_JIT_RISCV_REG_X29     29

// D_JIT_RISCV_REG_X30
//   constant: integer register x30's number; also named D_JIT_RISCV_REG_T5.
#define D_JIT_RISCV_REG_X30     30

// D_JIT_RISCV_REG_X31
//   constant: integer register x31's number; also named D_JIT_RISCV_REG_T6.
#define D_JIT_RISCV_REG_X31     31

// ABI aliases

// D_JIT_RISCV_REG_ZERO
//   constant: zero, which always reads as 0: x0.
#define D_JIT_RISCV_REG_ZERO   0

// D_JIT_RISCV_REG_RA
//   constant: ra, the return address: x1.
#define D_JIT_RISCV_REG_RA     1

// D_JIT_RISCV_REG_SP
//   constant: sp, the stack pointer: x2.
#define D_JIT_RISCV_REG_SP     2

// D_JIT_RISCV_REG_GP
//   constant: gp, the global pointer: x3.
#define D_JIT_RISCV_REG_GP     3

// D_JIT_RISCV_REG_TP
//   constant: tp, the thread pointer: x4.
#define D_JIT_RISCV_REG_TP     4

// D_JIT_RISCV_REG_T0
//   constant: t0, a temporary, not kept across calls: x5.
#define D_JIT_RISCV_REG_T0     5

// D_JIT_RISCV_REG_T1
//   constant: t1, a temporary, not kept across calls: x6.
#define D_JIT_RISCV_REG_T1     6

// D_JIT_RISCV_REG_T2
//   constant: t2, a temporary, not kept across calls: x7.
#define D_JIT_RISCV_REG_T2     7

// D_JIT_RISCV_REG_S0
//   constant: s0, kept across calls, and the frame pointer: x8.
#define D_JIT_RISCV_REG_S0     8

// D_JIT_RISCV_REG_FP
//   constant: fp, s0's other name, the frame pointer: x8.
#define D_JIT_RISCV_REG_FP     8

// D_JIT_RISCV_REG_S1
//   constant: s1, kept across calls: x9.
#define D_JIT_RISCV_REG_S1     9

// D_JIT_RISCV_REG_A0
//   constant: a0, the first argument register and the first result: x10.
#define D_JIT_RISCV_REG_A0     10

// D_JIT_RISCV_REG_A1
//   constant: a1, the second argument register and the second result: x11.
#define D_JIT_RISCV_REG_A1     11

// D_JIT_RISCV_REG_A2
//   constant: a2, the third argument register: x12.
#define D_JIT_RISCV_REG_A2     12

// D_JIT_RISCV_REG_A3
//   constant: a3, the fourth argument register: x13.
#define D_JIT_RISCV_REG_A3     13

// D_JIT_RISCV_REG_A4
//   constant: a4, the fifth argument register: x14.
#define D_JIT_RISCV_REG_A4     14

// D_JIT_RISCV_REG_A5
//   constant: a5, the sixth argument register: x15.
#define D_JIT_RISCV_REG_A5     15

// D_JIT_RISCV_REG_A6
//   constant: a6, the seventh argument register: x16.
#define D_JIT_RISCV_REG_A6     16

// D_JIT_RISCV_REG_A7
//   constant: a7, the eighth argument register: x17.
#define D_JIT_RISCV_REG_A7     17

// D_JIT_RISCV_REG_S2
//   constant: s2, kept across calls: x18.
#define D_JIT_RISCV_REG_S2     18

// D_JIT_RISCV_REG_S3
//   constant: s3, kept across calls: x19.
#define D_JIT_RISCV_REG_S3     19

// D_JIT_RISCV_REG_S4
//   constant: s4, kept across calls: x20.
#define D_JIT_RISCV_REG_S4     20

// D_JIT_RISCV_REG_S5
//   constant: s5, kept across calls: x21.
#define D_JIT_RISCV_REG_S5     21

// D_JIT_RISCV_REG_S6
//   constant: s6, kept across calls: x22.
#define D_JIT_RISCV_REG_S6     22

// D_JIT_RISCV_REG_S7
//   constant: s7, kept across calls: x23.
#define D_JIT_RISCV_REG_S7     23

// D_JIT_RISCV_REG_S8
//   constant: s8, kept across calls: x24.
#define D_JIT_RISCV_REG_S8     24

// D_JIT_RISCV_REG_S9
//   constant: s9, kept across calls: x25.
#define D_JIT_RISCV_REG_S9     25

// D_JIT_RISCV_REG_S10
//   constant: s10, kept across calls: x26.
#define D_JIT_RISCV_REG_S10    26

// D_JIT_RISCV_REG_S11
//   constant: s11, kept across calls: x27.
#define D_JIT_RISCV_REG_S11    27

// D_JIT_RISCV_REG_T3
//   constant: t3, a temporary, not kept across calls: x28.
#define D_JIT_RISCV_REG_T3     28

// D_JIT_RISCV_REG_T4
//   constant: t4, a temporary, not kept across calls: x29.
#define D_JIT_RISCV_REG_T4     29

// D_JIT_RISCV_REG_T5
//   constant: t5, a temporary, not kept across calls: x30.
#define D_JIT_RISCV_REG_T5     30

// D_JIT_RISCV_REG_T6
//   constant: t6, a temporary, not kept across calls: x31.
#define D_JIT_RISCV_REG_T6     31


//==============================================================================
// 3.  BASE OPCODES
//==============================================================================
//   The 7-bit opcode field of each instruction group; the emitters combine
// these with the funct3/funct7 selectors internally. Verified encodings.

// D_JIT_RISCV_OP_OP
//   constant: register-register ALU (add/sub/sll/.../and, mul).
#define D_JIT_RISCV_OP_OP         0x33

// D_JIT_RISCV_OP_OP_IMM
//   constant: register-immediate ALU (addi/andi/slli/...).
#define D_JIT_RISCV_OP_OP_IMM     0x13

// D_JIT_RISCV_OP_LOAD
//   constant: loads (lb/lh/lw/lbu/lhu, and RV64 lwu/ld).
#define D_JIT_RISCV_OP_LOAD       0x03

// D_JIT_RISCV_OP_STORE
//   constant: stores (sb/sh/sw, and RV64 sd).
#define D_JIT_RISCV_OP_STORE      0x23

// D_JIT_RISCV_OP_BRANCH
//   constant: conditional branches (beq/bne/blt/bge/bltu/bgeu).
#define D_JIT_RISCV_OP_BRANCH     0x63

// D_JIT_RISCV_OP_JAL
//   constant: jump and link (J-type).
#define D_JIT_RISCV_OP_JAL        0x6F

// D_JIT_RISCV_OP_JALR
//   constant: jump and link register (I-type).
#define D_JIT_RISCV_OP_JALR       0x67

// D_JIT_RISCV_OP_LUI
//   constant: load upper immediate (U-type).
#define D_JIT_RISCV_OP_LUI        0x37

// D_JIT_RISCV_OP_AUIPC
//   constant: add upper immediate to pc (U-type).
#define D_JIT_RISCV_OP_AUIPC      0x17

// D_JIT_RISCV_OP_OP_32
//   constant: RV64 word register-register ALU (addw/subw/...).
#define D_JIT_RISCV_OP_OP_32      0x3B

// D_JIT_RISCV_OP_OP_IMM_32
//   constant: RV64 word register-immediate ALU (addiw/slliw/...).
#define D_JIT_RISCV_OP_OP_IMM_32  0x1B


//==============================================================================
// 4.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands into the correct format and emits the 32-bit word.
// Register arguments are D_JIT_RISCV_REG_* numbers; branch/jump targets are
// dj_jit_label. Each returns 0 on success, -1 on an emit, immediate-range, or
// alignment error. Immediates for the I/S formats are signed 12-bit
// (-2048..2047); shift amounts are 0-31 (0-63 is RV64-only).

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 4.1    Register-register ALU (R-type)
//------------------------------------------------------------------------------
/**
 * @brief Emits add rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_add(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sub rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sll rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits slt rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_slt(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sltu rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sltu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits xor rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_xor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits srl rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_srl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sra rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits or rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_or(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits and rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_and(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits mul rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_mul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

// 4.2    Register-immediate ALU (I-type)
//------------------------------------------------------------------------------
/**
 * @brief Emits addi rd, rs1, #_imm (signed 12-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_addi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits slti rd, rs1, #_imm (signed 12-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_slti(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits sltiu rd, rs1, #_imm (signed 12-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sltiu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits xori rd, rs1, #_imm (signed 12-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_xori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits ori rd, rs1, #_imm (signed 12-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_ori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits andi rd, rs1, #_imm (signed 12-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_andi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

// 4.3    Shift-immediate
//------------------------------------------------------------------------------
/**
 * @brief Emits slli rd, rs1, #_shamt.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shamt  the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_slli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
);

/**
 * @brief Emits srli rd, rs1, #_shamt.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shamt  the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_srli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
);

/**
 * @brief Emits srai rd, rs1, #_shamt.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shamt  the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_srai(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
);

// 4.4    Loads
//------------------------------------------------------------------------------
/**
 * @brief Emits lb rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lb(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lh rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lh(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lw rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lbu rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lbu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lhu rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lhu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

// 4.5    Stores
//------------------------------------------------------------------------------
/**
 * @brief Emits sb src, _off(base) - store (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _src   the src register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sb(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sh src, _off(base) - store (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _src   the src register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sh(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sw src, _off(base) - store (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _src   the src register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sw(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
);

// 4.6    Upper immediates (U-type)
//------------------------------------------------------------------------------
/**
 * @brief Emits lui rd, #_imm20 - rd = _imm20 << 12 (low 20 bits used).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _imm20  the 20-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lui(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm20
);

/**
 * @brief Emits auipc rd, #_imm20 - rd = pc + (_imm20 << 12).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _imm20  the 20-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_auipc(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm20
);

// 4.7    Branches (+/-4 KB; targets are dj_jit_label, see jit.h)
//------------------------------------------------------------------------------
/**
 * @brief Emits beq rs1, rs2, _target - branch if rs1 == rs2.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in]     _rs2     the rs2 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_beq(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
);

/**
 * @brief Emits bne rs1, rs2, _target - branch if rs1 != rs2.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in]     _rs2     the rs2 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_bne(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
);

/**
 * @brief Emits blt rs1, rs2, _target - branch if rs1 < signed rs2.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in]     _rs2     the rs2 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_blt(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
);

/**
 * @brief Emits bge rs1, rs2, _target - branch if rs1 >= signed rs2.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in]     _rs2     the rs2 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_bge(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
);

/**
 * @brief Emits bltu rs1, rs2, _target - branch if rs1 < unsigned rs2.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in]     _rs2     the rs2 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_bltu(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
);

/**
 * @brief Emits bgeu rs1, rs2, _target - branch if rs1 >= unsigned rs2.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in]     _rs2     the rs2 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_bgeu(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
);

// 4.8    Jumps
//------------------------------------------------------------------------------
/**
 * @brief Emits jal rd, _target - jump and link; rd gets the return address
 *        (+/-1 MB).
 *
 * @note Use REG_RA for a call, REG_ZERO for a plain jump.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rd      the rd register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_jal(
    dj_jit_buffer* _buf,
    int            _rd,
    dj_jit_label*  _target
);

/**
 * @brief Emits jalr rd, _off(rs1) - indirect jump to (rs1 + _off) & ~1.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _off  the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_jalr(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _off
);

/**
 * @brief Emits j _target - unconditional jump (jal with rd = zero).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_j(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jal ra, _target - direct call within +/-1 MB.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_call(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits ret (jalr zero, 0(ra)).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_ret(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits jr rs1 (jalr zero, 0(rs1)) - indirect jump.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_jr(
    dj_jit_buffer* _buf,
    int            _rs1
);

/**
 * @brief Emits beqz rs1, _target (beq rs1, zero).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_beqz(
    dj_jit_buffer* _buf,
    int            _rs1,
    dj_jit_label*  _target
);

/**
 * @brief Emits bnez rs1, _target (bne rs1, zero).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs1     the rs1 register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_riscv_emit_bnez(
    dj_jit_buffer* _buf,
    int            _rs1,
    dj_jit_label*  _target
);

// 4.9    Pseudo-instructions
//------------------------------------------------------------------------------
/**
 * @brief Emits nop (addi zero, zero, 0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_nop(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits mv rd, rs (addi rd, rs, 0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_mv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
);

/**
 * @brief Loads a signed 32-bit immediate into rd: one addi when it fits in 12
 *        bits, otherwise lui followed by addi, or by xori from 0x7FFFF800 up
 *        (valid on RV32 and RV64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_li(
    dj_jit_buffer* _buf,
    int            _rd,
    int32_t        _imm
);

// 4.10   RV64I-ONLY (do not emit for an RV32 target)
//------------------------------------------------------------------------------
/**
 * @brief Emits lwu rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_lwu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits ld rd, _off(base) - load (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rd    the rd register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_ld(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sd src, _off(base) - store (signed 12-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _src   the src register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sd(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits addiw rd, rs1, #_imm - 32-bit add-immediate (RV64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_addiw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits slliw rd, rs1, #_shamt - 32-bit shift (RV64, shamt 0-31).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shamt  the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_slliw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
);

/**
 * @brief Emits srliw rd, rs1, #_shamt - 32-bit shift (RV64, shamt 0-31).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shamt  the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_srliw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
);

/**
 * @brief Emits sraiw rd, rs1, #_shamt - 32-bit shift (RV64, shamt 0-31).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shamt  the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sraiw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
);

/**
 * @brief Emits addw rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_addw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits subw rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_subw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sllw rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sllw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits srlw rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_srlw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sraw rd, rs1, rs2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_riscv_emit_sraw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

// 4.11   Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the reg register, 0 to 31.
 * @return the ABI name ("zero","ra","sp","a0",...) or "?".
 */
const char*
d_jit_riscv_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_RISCV_H
