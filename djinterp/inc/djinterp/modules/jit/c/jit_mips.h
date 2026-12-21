/*******************************************************************************
* djinterp [jit]                                                      jit_mips.h
*
* djinterp MIPS (MIPS32 / MIPS64) JIT encoder (fixed-width 32-bit words):
*   The MIPS half of the djinterp JIT. As with RISC-V, the MIPS32 and MIPS64
* base encodings are identical (register width is not encoded), so one module
* serves both; MIPS64 differs only by adding the doubleword (d*) instructions,
* which are isolated in section L and must not be emitted for a MIPS32 target.
*
*   IMPORTANT - BRANCH DELAY SLOTS: every branch and jump on MIPS has a delay
* slot - the single instruction after it always executes, before the transfer.
* These emitters emit only the branch word; the caller MUST follow every branch
* or jump with a delay-slot instruction (emit_nop for a bubble, or a useful one
* moved into it). Nothing is inserted automatically.
*
*   ENDIANNESS: words are emitted little-endian (the mipsel / mips64el
* convention of most embedded and Loongson targets, matching the buffer's
* emit primitives). A big-endian target needs byte-swapped emission.
*
*   Three formats: R (opcode 0 or SPECIAL2, a funct selects the operation), I
* (opcode, rs, rt, imm16), J (opcode, 26-bit index). Register-relative branches
* are PC-relative and take a dj_jit_label (see jit.h); j/jal take an absolute
* target within the 256 MB region. All encodings verified via llvm-mc (mipsel
* and mips64el).
*
*   Registers are the 32 GPRs, as R0-R31 and by ABI name (zero, at, v0, a0, t0,
* s0, sp, ra, ...). R0 is always zero.
*
*   NAMING CONVENTION:
*     D_JIT_MIPS_REG_[NAME] - a register operand number (0-31)
*     D_JIT_MIPS_OP_[NAME]  - a 6-bit opcode field value
*     D_JIT_MIPS_FN_[NAME]  - a 6-bit funct field value (opcode 0 / SPECIAL2)
*     d_jit_mips_emit_*     - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_mips_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_MIPS32 or D_ENV_JIT_TARGET_MIPS64 (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_mips.h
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
3.  OPCODE AND FUNCT FIELD VALUES
    -----------------------------
4.  INSTRUCTION EMITTERS
    --------------------
    1.  Register ALU (R-type)
    2.  Shifts
    3.  Multiply / divide (HI/LO)
    4.  Register-immediate (I-type)
    5.  Loads / stores
    6.  Jumps (delay slot applies)
    7.  Pseudo-instructions
    8.  MIPS64-ONLY (do not emit for a MIPS32 target)
    9.  Diagnostics
*/

#ifndef DJINTERP_C_JIT_MIPS_H
#define DJINTERP_C_JIT_MIPS_H 1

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
// D_JIT_MIPS_ENCODING
//   feature: 1, indicating the MIPS encoder is available.
#ifndef D_JIT_MIPS_ENCODING
    #define D_JIT_MIPS_ENCODING 1
#endif  // D_JIT_MIPS_ENCODING


//==============================================================================
// 2.  REGISTER OPERAND NUMBERS
//==============================================================================
//   The 32 general-purpose registers as R0-R31, plus the standard O32/N64 ABI
// aliases. R0 (zero) always reads as 0; writes to it are discarded. s8 is an
// alias of fp (R30).

// D_JIT_MIPS_REG_R0
//   constant: general-purpose register r0's number; also named
// D_JIT_MIPS_REG_ZERO.
#define D_JIT_MIPS_REG_R0      0

// D_JIT_MIPS_REG_R1
//   constant: general-purpose register r1's number; also named
// D_JIT_MIPS_REG_AT.
#define D_JIT_MIPS_REG_R1      1

// D_JIT_MIPS_REG_R2
//   constant: general-purpose register r2's number; also named
// D_JIT_MIPS_REG_V0.
#define D_JIT_MIPS_REG_R2      2

// D_JIT_MIPS_REG_R3
//   constant: general-purpose register r3's number; also named
// D_JIT_MIPS_REG_V1.
#define D_JIT_MIPS_REG_R3      3

// D_JIT_MIPS_REG_R4
//   constant: general-purpose register r4's number; also named
// D_JIT_MIPS_REG_A0.
#define D_JIT_MIPS_REG_R4      4

// D_JIT_MIPS_REG_R5
//   constant: general-purpose register r5's number; also named
// D_JIT_MIPS_REG_A1.
#define D_JIT_MIPS_REG_R5      5

// D_JIT_MIPS_REG_R6
//   constant: general-purpose register r6's number; also named
// D_JIT_MIPS_REG_A2.
#define D_JIT_MIPS_REG_R6      6

// D_JIT_MIPS_REG_R7
//   constant: general-purpose register r7's number; also named
// D_JIT_MIPS_REG_A3.
#define D_JIT_MIPS_REG_R7      7

// D_JIT_MIPS_REG_R8
//   constant: general-purpose register r8's number; also named
// D_JIT_MIPS_REG_T0.
#define D_JIT_MIPS_REG_R8      8

// D_JIT_MIPS_REG_R9
//   constant: general-purpose register r9's number; also named
// D_JIT_MIPS_REG_T1.
#define D_JIT_MIPS_REG_R9      9

// D_JIT_MIPS_REG_R10
//   constant: general-purpose register r10's number; also named
// D_JIT_MIPS_REG_T2.
#define D_JIT_MIPS_REG_R10     10

// D_JIT_MIPS_REG_R11
//   constant: general-purpose register r11's number; also named
// D_JIT_MIPS_REG_T3.
#define D_JIT_MIPS_REG_R11     11

// D_JIT_MIPS_REG_R12
//   constant: general-purpose register r12's number; also named
// D_JIT_MIPS_REG_T4.
#define D_JIT_MIPS_REG_R12     12

// D_JIT_MIPS_REG_R13
//   constant: general-purpose register r13's number; also named
// D_JIT_MIPS_REG_T5.
#define D_JIT_MIPS_REG_R13     13

// D_JIT_MIPS_REG_R14
//   constant: general-purpose register r14's number; also named
// D_JIT_MIPS_REG_T6.
#define D_JIT_MIPS_REG_R14     14

// D_JIT_MIPS_REG_R15
//   constant: general-purpose register r15's number; also named
// D_JIT_MIPS_REG_T7.
#define D_JIT_MIPS_REG_R15     15

// D_JIT_MIPS_REG_R16
//   constant: general-purpose register r16's number; also named
// D_JIT_MIPS_REG_S0.
#define D_JIT_MIPS_REG_R16     16

// D_JIT_MIPS_REG_R17
//   constant: general-purpose register r17's number; also named
// D_JIT_MIPS_REG_S1.
#define D_JIT_MIPS_REG_R17     17

// D_JIT_MIPS_REG_R18
//   constant: general-purpose register r18's number; also named
// D_JIT_MIPS_REG_S2.
#define D_JIT_MIPS_REG_R18     18

// D_JIT_MIPS_REG_R19
//   constant: general-purpose register r19's number; also named
// D_JIT_MIPS_REG_S3.
#define D_JIT_MIPS_REG_R19     19

// D_JIT_MIPS_REG_R20
//   constant: general-purpose register r20's number; also named
// D_JIT_MIPS_REG_S4.
#define D_JIT_MIPS_REG_R20     20

// D_JIT_MIPS_REG_R21
//   constant: general-purpose register r21's number; also named
// D_JIT_MIPS_REG_S5.
#define D_JIT_MIPS_REG_R21     21

// D_JIT_MIPS_REG_R22
//   constant: general-purpose register r22's number; also named
// D_JIT_MIPS_REG_S6.
#define D_JIT_MIPS_REG_R22     22

// D_JIT_MIPS_REG_R23
//   constant: general-purpose register r23's number; also named
// D_JIT_MIPS_REG_S7.
#define D_JIT_MIPS_REG_R23     23

// D_JIT_MIPS_REG_R24
//   constant: general-purpose register r24's number; also named
// D_JIT_MIPS_REG_T8.
#define D_JIT_MIPS_REG_R24     24

// D_JIT_MIPS_REG_R25
//   constant: general-purpose register r25's number; also named
// D_JIT_MIPS_REG_T9.
#define D_JIT_MIPS_REG_R25     25

// D_JIT_MIPS_REG_R26
//   constant: general-purpose register r26's number; also named
// D_JIT_MIPS_REG_K0.
#define D_JIT_MIPS_REG_R26     26

// D_JIT_MIPS_REG_R27
//   constant: general-purpose register r27's number; also named
// D_JIT_MIPS_REG_K1.
#define D_JIT_MIPS_REG_R27     27

// D_JIT_MIPS_REG_R28
//   constant: general-purpose register r28's number; also named
// D_JIT_MIPS_REG_GP.
#define D_JIT_MIPS_REG_R28     28

// D_JIT_MIPS_REG_R29
//   constant: general-purpose register r29's number; also named
// D_JIT_MIPS_REG_SP.
#define D_JIT_MIPS_REG_R29     29

// D_JIT_MIPS_REG_R30
//   constant: general-purpose register r30's number; also named
// D_JIT_MIPS_REG_FP and D_JIT_MIPS_REG_S8.
#define D_JIT_MIPS_REG_R30     30

// D_JIT_MIPS_REG_R31
//   constant: general-purpose register r31's number; also named
// D_JIT_MIPS_REG_RA.
#define D_JIT_MIPS_REG_R31     31

// ABI aliases

// D_JIT_MIPS_REG_ZERO
//   constant: zero, which always reads as 0: r0.
#define D_JIT_MIPS_REG_ZERO   0

// D_JIT_MIPS_REG_AT
//   constant: at, the assembler temporary: r1.
#define D_JIT_MIPS_REG_AT     1

// D_JIT_MIPS_REG_V0
//   constant: v0, the first result register: r2.
#define D_JIT_MIPS_REG_V0     2

// D_JIT_MIPS_REG_V1
//   constant: v1, the second result register: r3.
#define D_JIT_MIPS_REG_V1     3

// D_JIT_MIPS_REG_A0
//   constant: a0, the first argument register: r4.
#define D_JIT_MIPS_REG_A0     4

// D_JIT_MIPS_REG_A1
//   constant: a1, the second argument register: r5.
#define D_JIT_MIPS_REG_A1     5

// D_JIT_MIPS_REG_A2
//   constant: a2, the third argument register: r6.
#define D_JIT_MIPS_REG_A2     6

// D_JIT_MIPS_REG_A3
//   constant: a3, the fourth argument register: r7.
#define D_JIT_MIPS_REG_A3     7

// D_JIT_MIPS_REG_T0
//   constant: t0, a temporary, not kept across calls: r8.
#define D_JIT_MIPS_REG_T0     8

// D_JIT_MIPS_REG_T1
//   constant: t1, a temporary, not kept across calls: r9.
#define D_JIT_MIPS_REG_T1     9

// D_JIT_MIPS_REG_T2
//   constant: t2, a temporary, not kept across calls: r10.
#define D_JIT_MIPS_REG_T2     10

// D_JIT_MIPS_REG_T3
//   constant: t3, a temporary, not kept across calls: r11.
#define D_JIT_MIPS_REG_T3     11

// D_JIT_MIPS_REG_T4
//   constant: t4, a temporary, not kept across calls: r12.
#define D_JIT_MIPS_REG_T4     12

// D_JIT_MIPS_REG_T5
//   constant: t5, a temporary, not kept across calls: r13.
#define D_JIT_MIPS_REG_T5     13

// D_JIT_MIPS_REG_T6
//   constant: t6, a temporary, not kept across calls: r14.
#define D_JIT_MIPS_REG_T6     14

// D_JIT_MIPS_REG_T7
//   constant: t7, a temporary, not kept across calls: r15.
#define D_JIT_MIPS_REG_T7     15

// D_JIT_MIPS_REG_S0
//   constant: s0, kept across calls: r16.
#define D_JIT_MIPS_REG_S0     16

// D_JIT_MIPS_REG_S1
//   constant: s1, kept across calls: r17.
#define D_JIT_MIPS_REG_S1     17

// D_JIT_MIPS_REG_S2
//   constant: s2, kept across calls: r18.
#define D_JIT_MIPS_REG_S2     18

// D_JIT_MIPS_REG_S3
//   constant: s3, kept across calls: r19.
#define D_JIT_MIPS_REG_S3     19

// D_JIT_MIPS_REG_S4
//   constant: s4, kept across calls: r20.
#define D_JIT_MIPS_REG_S4     20

// D_JIT_MIPS_REG_S5
//   constant: s5, kept across calls: r21.
#define D_JIT_MIPS_REG_S5     21

// D_JIT_MIPS_REG_S6
//   constant: s6, kept across calls: r22.
#define D_JIT_MIPS_REG_S6     22

// D_JIT_MIPS_REG_S7
//   constant: s7, kept across calls: r23.
#define D_JIT_MIPS_REG_S7     23

// D_JIT_MIPS_REG_T8
//   constant: t8, a temporary, not kept across calls: r24.
#define D_JIT_MIPS_REG_T8     24

// D_JIT_MIPS_REG_T9
//   constant: t9, a temporary, not kept across calls: r25.
#define D_JIT_MIPS_REG_T9     25

// D_JIT_MIPS_REG_K0
//   constant: k0, kept for the kernel: r26.
#define D_JIT_MIPS_REG_K0     26

// D_JIT_MIPS_REG_K1
//   constant: k1, kept for the kernel: r27.
#define D_JIT_MIPS_REG_K1     27

// D_JIT_MIPS_REG_GP
//   constant: gp, the global pointer: r28.
#define D_JIT_MIPS_REG_GP     28

// D_JIT_MIPS_REG_SP
//   constant: sp, the stack pointer: r29.
#define D_JIT_MIPS_REG_SP     29

// D_JIT_MIPS_REG_FP
//   constant: fp, the frame pointer: r30.
#define D_JIT_MIPS_REG_FP     30

// D_JIT_MIPS_REG_S8
//   constant: s8, the frame pointer's other name: r30.
#define D_JIT_MIPS_REG_S8     30

// D_JIT_MIPS_REG_RA
//   constant: ra, the return address: r31.
#define D_JIT_MIPS_REG_RA     31


//==============================================================================
// 3.  OPCODE AND FUNCT FIELD VALUES
//==============================================================================
//   The primary opcode (bits 31-26) and, for opcode 0 (SPECIAL) and SPECIAL2,
// the funct (bits 5-0). The emitters combine these internally; verified.

// - primary opcodes (I-/J-type; opcode 0 is SPECIAL, 0x1C is SPECIAL2) -

// D_JIT_MIPS_OP_SPECIAL
//   constant: the primary opcode SPECIAL (0), whose funct field names the
// operation.
#define D_JIT_MIPS_OP_SPECIAL   0x00

// D_JIT_MIPS_OP_REGIMM
//   constant: the primary opcode REGIMM (1), whose rt field names the branch.
#define D_JIT_MIPS_OP_REGIMM    0x01

// D_JIT_MIPS_OP_J
//   constant: the primary opcode of j.
#define D_JIT_MIPS_OP_J         0x02

// D_JIT_MIPS_OP_JAL
//   constant: the primary opcode of jal.
#define D_JIT_MIPS_OP_JAL       0x03

// D_JIT_MIPS_OP_BEQ
//   constant: the primary opcode of beq.
#define D_JIT_MIPS_OP_BEQ       0x04

// D_JIT_MIPS_OP_BNE
//   constant: the primary opcode of bne.
#define D_JIT_MIPS_OP_BNE       0x05

// D_JIT_MIPS_OP_BLEZ
//   constant: the primary opcode of blez.
#define D_JIT_MIPS_OP_BLEZ      0x06

// D_JIT_MIPS_OP_BGTZ
//   constant: the primary opcode of bgtz.
#define D_JIT_MIPS_OP_BGTZ      0x07

// D_JIT_MIPS_OP_ADDI
//   constant: the primary opcode of addi.
#define D_JIT_MIPS_OP_ADDI      0x08

// D_JIT_MIPS_OP_ADDIU
//   constant: the primary opcode of addiu.
#define D_JIT_MIPS_OP_ADDIU     0x09

// D_JIT_MIPS_OP_SLTI
//   constant: the primary opcode of slti.
#define D_JIT_MIPS_OP_SLTI      0x0A

// D_JIT_MIPS_OP_SLTIU
//   constant: the primary opcode of sltiu.
#define D_JIT_MIPS_OP_SLTIU     0x0B

// D_JIT_MIPS_OP_ANDI
//   constant: the primary opcode of andi.
#define D_JIT_MIPS_OP_ANDI      0x0C

// D_JIT_MIPS_OP_ORI
//   constant: the primary opcode of ori.
#define D_JIT_MIPS_OP_ORI       0x0D

// D_JIT_MIPS_OP_XORI
//   constant: the primary opcode of xori.
#define D_JIT_MIPS_OP_XORI      0x0E

// D_JIT_MIPS_OP_LUI
//   constant: the primary opcode of lui.
#define D_JIT_MIPS_OP_LUI       0x0F

// D_JIT_MIPS_OP_SPECIAL2
//   constant: the primary opcode SPECIAL2 (0x1C), whose funct field names the
// operation.
#define D_JIT_MIPS_OP_SPECIAL2  0x1C

// D_JIT_MIPS_OP_DADDI
//   constant: the primary opcode of daddi.
#define D_JIT_MIPS_OP_DADDI     0x18

// D_JIT_MIPS_OP_DADDIU
//   constant: the primary opcode of daddiu.
#define D_JIT_MIPS_OP_DADDIU    0x19

// D_JIT_MIPS_OP_LB
//   constant: the primary opcode of lb.
#define D_JIT_MIPS_OP_LB        0x20

// D_JIT_MIPS_OP_LH
//   constant: the primary opcode of lh.
#define D_JIT_MIPS_OP_LH        0x21

// D_JIT_MIPS_OP_LW
//   constant: the primary opcode of lw.
#define D_JIT_MIPS_OP_LW        0x23

// D_JIT_MIPS_OP_LBU
//   constant: the primary opcode of lbu.
#define D_JIT_MIPS_OP_LBU       0x24

// D_JIT_MIPS_OP_LHU
//   constant: the primary opcode of lhu.
#define D_JIT_MIPS_OP_LHU       0x25

// D_JIT_MIPS_OP_LWU
//   constant: the primary opcode of lwu.
#define D_JIT_MIPS_OP_LWU       0x27

// D_JIT_MIPS_OP_SB
//   constant: the primary opcode of sb.
#define D_JIT_MIPS_OP_SB        0x28

// D_JIT_MIPS_OP_SH
//   constant: the primary opcode of sh.
#define D_JIT_MIPS_OP_SH        0x29

// D_JIT_MIPS_OP_SW
//   constant: the primary opcode of sw.
#define D_JIT_MIPS_OP_SW        0x2B

// D_JIT_MIPS_OP_LD
//   constant: the primary opcode of ld.
#define D_JIT_MIPS_OP_LD        0x37

// D_JIT_MIPS_OP_SD
//   constant: the primary opcode of sd.
#define D_JIT_MIPS_OP_SD        0x3F

// - SPECIAL (opcode 0) funct values -

// D_JIT_MIPS_FN_SLL
//   constant: the SPECIAL funct of sll.
#define D_JIT_MIPS_FN_SLL       0x00

// D_JIT_MIPS_FN_SRL
//   constant: the SPECIAL funct of srl.
#define D_JIT_MIPS_FN_SRL       0x02

// D_JIT_MIPS_FN_SRA
//   constant: the SPECIAL funct of sra.
#define D_JIT_MIPS_FN_SRA       0x03

// D_JIT_MIPS_FN_SLLV
//   constant: the SPECIAL funct of sllv.
#define D_JIT_MIPS_FN_SLLV      0x04

// D_JIT_MIPS_FN_SRLV
//   constant: the SPECIAL funct of srlv.
#define D_JIT_MIPS_FN_SRLV      0x06

// D_JIT_MIPS_FN_SRAV
//   constant: the SPECIAL funct of srav.
#define D_JIT_MIPS_FN_SRAV      0x07

// D_JIT_MIPS_FN_JR
//   constant: the SPECIAL funct of jr.
#define D_JIT_MIPS_FN_JR        0x08

// D_JIT_MIPS_FN_JALR
//   constant: the SPECIAL funct of jalr.
#define D_JIT_MIPS_FN_JALR      0x09

// D_JIT_MIPS_FN_MFHI
//   constant: the SPECIAL funct of mfhi.
#define D_JIT_MIPS_FN_MFHI      0x10

// D_JIT_MIPS_FN_MFLO
//   constant: the SPECIAL funct of mflo.
#define D_JIT_MIPS_FN_MFLO      0x12

// D_JIT_MIPS_FN_MULT
//   constant: the SPECIAL funct of mult.
#define D_JIT_MIPS_FN_MULT      0x18

// D_JIT_MIPS_FN_MULTU
//   constant: the SPECIAL funct of multu.
#define D_JIT_MIPS_FN_MULTU     0x19

// D_JIT_MIPS_FN_DIV
//   constant: the SPECIAL funct of div.
#define D_JIT_MIPS_FN_DIV       0x1A

// D_JIT_MIPS_FN_DIVU
//   constant: the SPECIAL funct of divu.
#define D_JIT_MIPS_FN_DIVU      0x1B

// D_JIT_MIPS_FN_ADD
//   constant: the SPECIAL funct of add.
#define D_JIT_MIPS_FN_ADD       0x20

// D_JIT_MIPS_FN_ADDU
//   constant: the SPECIAL funct of addu.
#define D_JIT_MIPS_FN_ADDU      0x21

// D_JIT_MIPS_FN_SUB
//   constant: the SPECIAL funct of sub.
#define D_JIT_MIPS_FN_SUB       0x22

// D_JIT_MIPS_FN_SUBU
//   constant: the SPECIAL funct of subu.
#define D_JIT_MIPS_FN_SUBU      0x23

// D_JIT_MIPS_FN_AND
//   constant: the SPECIAL funct of and.
#define D_JIT_MIPS_FN_AND       0x24

// D_JIT_MIPS_FN_OR
//   constant: the SPECIAL funct of or.
#define D_JIT_MIPS_FN_OR        0x25

// D_JIT_MIPS_FN_XOR
//   constant: the SPECIAL funct of xor.
#define D_JIT_MIPS_FN_XOR       0x26

// D_JIT_MIPS_FN_NOR
//   constant: the SPECIAL funct of nor.
#define D_JIT_MIPS_FN_NOR       0x27

// D_JIT_MIPS_FN_SLT
//   constant: the SPECIAL funct of slt.
#define D_JIT_MIPS_FN_SLT       0x2A

// D_JIT_MIPS_FN_SLTU
//   constant: the SPECIAL funct of sltu.
#define D_JIT_MIPS_FN_SLTU      0x2B

// D_JIT_MIPS_FN_DADD
//   constant: the SPECIAL funct of dadd.
#define D_JIT_MIPS_FN_DADD      0x2C

// D_JIT_MIPS_FN_DADDU
//   constant: the SPECIAL funct of daddu.
#define D_JIT_MIPS_FN_DADDU     0x2D

// D_JIT_MIPS_FN_DSUB
//   constant: the SPECIAL funct of dsub.
#define D_JIT_MIPS_FN_DSUB      0x2E

// D_JIT_MIPS_FN_DSUBU
//   constant: the SPECIAL funct of dsubu.
#define D_JIT_MIPS_FN_DSUBU     0x2F

// D_JIT_MIPS_FN_DSLL
//   constant: the SPECIAL funct of dsll.
#define D_JIT_MIPS_FN_DSLL      0x38

// D_JIT_MIPS_FN_DSRL
//   constant: the SPECIAL funct of dsrl.
#define D_JIT_MIPS_FN_DSRL      0x3A

// D_JIT_MIPS_FN_DSRA
//   constant: the SPECIAL funct of dsra.
#define D_JIT_MIPS_FN_DSRA      0x3B

// D_JIT_MIPS_FN_DSLL32
//   constant: the SPECIAL funct of dsll32.
#define D_JIT_MIPS_FN_DSLL32    0x3C

// D_JIT_MIPS_FN_DSRL32
//   constant: the SPECIAL funct of dsrl32.
#define D_JIT_MIPS_FN_DSRL32    0x3E

// D_JIT_MIPS_FN_DSRA32
//   constant: the SPECIAL funct of dsra32.
#define D_JIT_MIPS_FN_DSRA32    0x3F

// D_JIT_MIPS_FN_DSLLV
//   constant: the SPECIAL funct of dsllv.
#define D_JIT_MIPS_FN_DSLLV     0x14

// D_JIT_MIPS_FN_DSRLV
//   constant: the SPECIAL funct of dsrlv.
#define D_JIT_MIPS_FN_DSRLV     0x16

// D_JIT_MIPS_FN_DSRAV
//   constant: the SPECIAL funct of dsrav.
#define D_JIT_MIPS_FN_DSRAV     0x17

// D_JIT_MIPS_FN_DMULT
//   constant: the SPECIAL funct of dmult.
#define D_JIT_MIPS_FN_DMULT     0x1C

// D_JIT_MIPS_FN_DMULTU
//   constant: the SPECIAL funct of dmultu.
#define D_JIT_MIPS_FN_DMULTU    0x1D

// - SPECIAL2 (opcode 0x1C) funct, and REGIMM (opcode 0x01) rt selectors -

// D_JIT_MIPS_FN_MUL
//   constant: the SPECIAL2 funct of mul rd, rs, rt.
#define D_JIT_MIPS_FN_MUL     0x02

// D_JIT_MIPS_RT_BLTZ
//   constant: the REGIMM rt field of bltz.
#define D_JIT_MIPS_RT_BLTZ    0x00

// D_JIT_MIPS_RT_BGEZ
//   constant: the REGIMM rt field of bgez.
#define D_JIT_MIPS_RT_BGEZ    0x01

// D_JIT_MIPS_RT_BGEZAL
//   constant: the REGIMM rt field of bgezal (bal when rs is zero).
#define D_JIT_MIPS_RT_BGEZAL  0x11


//==============================================================================
// 4.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands into the correct format and emits the 32-bit word.
// Register arguments are D_JIT_MIPS_REG_* numbers; PC-relative branch targets
// are dj_jit_label. Returns 0 on success, -1 on an emit, immediate-range, or
// branch-range error. I-type immediates are 16-bit; shift amounts are 0-31.
// Remember the delay slot after every branch and jump.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 4.1    Register ALU (R-type)
//------------------------------------------------------------------------------
/**
 * @brief Emits add rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_add(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits addu rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_addu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits sub rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits subu rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_subu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits and rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_and(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits or rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_or(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits xor rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_xor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits nor rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_nor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits slt rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_slt(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits sltu rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sltu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits mul rd, rs, rt (3-operand multiply, low word to rd).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_mul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

// 4.2    Shifts
//------------------------------------------------------------------------------
/**
 * @brief Emits sll rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits srl rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_srl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits sra rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits sllv rd, rt, rs (rd = rt shifted by rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sllv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
);

/**
 * @brief Emits srlv rd, rt, rs (rd = rt shifted by rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_srlv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
);

/**
 * @brief Emits srav rd, rt, rs (rd = rt shifted by rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_srav(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
);

// 4.3    Multiply / divide (HI/LO)
//------------------------------------------------------------------------------
/**
 * @brief Emits mult rs, rt (result in HI/LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_mult(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits multu rs, rt (result in HI/LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_multu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits div rs, rt (result in HI/LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_div(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits divu rs, rt (result in HI/LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_divu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits mfhi rd (rd = HI).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_mfhi(
    dj_jit_buffer* _buf,
    int            _rd
);

/**
 * @brief Emits mflo rd (rd = LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_mflo(
    dj_jit_buffer* _buf,
    int            _rd
);

// 4.4    Register-immediate (I-type)
//------------------------------------------------------------------------------
/**
 * @brief Emits addi rt, rs, #_imm (signed 16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_addi(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
);

/**
 * @brief Emits addiu rt, rs, #_imm (signed 16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_addiu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
);

/**
 * @brief Emits slti rt, rs, #_imm (signed 16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_slti(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
);

/**
 * @brief Emits sltiu rt, rs, #_imm (signed 16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sltiu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
);

/**
 * @brief Emits andi rt, rs, #_imm (16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_andi(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    uint32_t       _imm
);

/**
 * @brief Emits ori rt, rs, #_imm (16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_ori(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    uint32_t       _imm
);

/**
 * @brief Emits xori rt, rs, #_imm (16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_xori(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    uint32_t       _imm
);

/**
 * @brief Emits lui rt, #_imm16 (rt = _imm16 << 16).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rt     the rt register, 0 to 31.
 * @param[in]     _imm16  the 16-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lui(
    dj_jit_buffer* _buf,
    int            _rt,
    uint32_t       _imm16
);

// 4.5    Loads / stores
//------------------------------------------------------------------------------
/**
 * @brief Emits lb rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lb(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lh rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lh(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lw rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lbu rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lbu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lhu rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lhu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sb rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sb(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sh rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sh(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sw rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

// ---------------------------------------------------------------------------
// branches (PC-relative, +/-128 KB; targets are dj_jit_label)
// NOTE: each must be followed by a delay-slot instruction.
// ---------------------------------------------------------------------------

/**
 * @brief Emits beq rs, rt, _target (branch if rs == rt).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in]     _rt      the rt register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_beq(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt,
    dj_jit_label*  _target
);

/**
 * @brief Emits bne rs, rt, _target (branch if rs != rt).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in]     _rt      the rt register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_bne(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt,
    dj_jit_label*  _target
);

/**
 * @brief Emits blez rs, _target (branch if rs <= 0, signed).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_blez(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _target
);

/**
 * @brief Emits bgtz rs, _target (branch if rs > 0, signed).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_bgtz(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _target
);

/**
 * @brief Emits bltz rs, _target (branch if rs < 0, signed).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_bltz(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _target
);

/**
 * @brief Emits bgez rs, _target (branch if rs >= 0, signed).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_bgez(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _target
);

/**
 * @brief Emits beqz rs, _target (beq rs, zero).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_beqz(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _target
);

/**
 * @brief Emits bnez rs, _target (bne rs, zero).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _rs      the rs register, 0 to 31.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_bnez(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _target
);

/**
 * @brief Emits b _target - unconditional branch (beq zero, zero).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bal _target - PC-relative call (bgezal zero); ra = return.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_mips_emit_bal(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

// 4.6    Jumps (delay slot applies)
//------------------------------------------------------------------------------
/**
 * @brief Emits jr rs - jump to the address in rs (use REG_RA to return).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_jr(
    dj_jit_buffer* _buf,
    int            _rs
);

/**
 * @brief Emits jalr rd, rs - call via rs; rd gets the return address.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_jalr(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
);

/**
 * @brief Emits j _target_addr - absolute jump; the target must share the
 *        current 256 MB region (index = (_target_addr >> 2) & 0x3FFFFFF).
 *
 * @param[in,out] _buf          the buffer the instruction is appended to.
 * @param[in]     _target_addr  the absolute target address.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_j(
    dj_jit_buffer* _buf,
    uint32_t       _target_addr
);

/**
 * @brief Emits jal _target_addr - absolute call (same region constraint).
 *
 * @param[in,out] _buf          the buffer the instruction is appended to.
 * @param[in]     _target_addr  the absolute target address.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_jal(
    dj_jit_buffer* _buf,
    uint32_t       _target_addr
);

// 4.7    Pseudo-instructions
//------------------------------------------------------------------------------
/**
 * @brief Emits nop (sll zero, zero, 0 = 0x00000000).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_nop(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits move rd, rs (addu rd, rs, zero).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_move(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
);

/**
 * @brief Loads a 32-bit immediate into rt: one ori/addiu when it fits in 16
 *        bits, otherwise lui+ori (sign-extended into a 64-bit reg on MIPS64).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_li(
    dj_jit_buffer* _buf,
    int            _rt,
    int32_t        _imm
);

// 4.8    MIPS64-ONLY (do not emit for a MIPS32 target)
//------------------------------------------------------------------------------
/**
 * @brief Emits dadd rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dadd(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits daddu rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_daddu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits dsub rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits dsubu rd, rs, rt.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsubu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits daddiu rt, rs, #_imm (signed 16-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_daddiu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
);

/**
 * @brief Emits dsll rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits dsrl rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsrl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits dsra rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits dsll32 rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsll32(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits dsrl32 rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsrl32(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits dsra32 rd, rt, #_sa (rd = rt shifted by _sa).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _sa   the shift amount.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsra32(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
);

/**
 * @brief Emits dsllv rd, rt, rs (rd = rt shifted by rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsllv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
);

/**
 * @brief Emits dsrlv rd, rt, rs (rd = rt shifted by rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsrlv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
);

/**
 * @brief Emits dsrav rd, rt, rs (rd = rt shifted by rs).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dsrav(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
);

/**
 * @brief Emits dmult rs, rt (result in HI/LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dmult(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits dmultu rs, rt (result in HI/LO).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @param[in]     _rt   the rt register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_dmultu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
);

/**
 * @brief Emits ld rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_ld(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits sd rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_sd(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

/**
 * @brief Emits lwu rt, _off(base) (signed 16-bit offset).
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _rt    the rt register, 0 to 31.
 * @param[in]     _base  the base register of the address, 0 to 31.
 * @param[in]     _off   the signed byte offset.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_mips_emit_lwu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
);

// 4.9    Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the reg register, 0 to 31.
 * @return the ABI name ("zero","ra","sp","a0",...) or "?".
 */
const char*
d_jit_mips_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_MIPS_H
