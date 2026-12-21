/*******************************************************************************
* djinterp [jit]                                                     jit_s390x.h
*
* djinterp s390x (IBM z/Architecture) JIT encoder (variable-length, big-endian)
*   The z/Architecture (64-bit s390x) half of the djinterp JIT. Unlike every
* other target so far, instructions are VARIABLE LENGTH - 2, 4, or 6 bytes -
* and, like SPARC, BIG-ENDIAN. Each emitter writes its exact byte length most-
* significant-byte first, and the two branch relocations do big-endian
* read-modify-writes on the displacement field.
*
*   TWO-OPERAND FORM: the classic instructions accumulate in place, r1 = r1 op
* r2 (like x86), not the three-operand r1 = r2 op r3 of the RISC targets. The
* distinct-operand 'K' variants are not emitted here; compose with a copy (lgr)
* first when you need the source preserved.
*
*   ADDRESSING: storage operands are disp(index, base); pass index or base 0
* for 'none' (r0 as base or index means zero, not r0's contents). The RX forms
* take a 12-bit UNSIGNED displacement (0..4095); RXY and 64-bit forms take a
* 64-bit ops) take a 20-bit SIGNED displacement.
*
* 20-bit SIGNED displacement.
*
*   CONDITION CODE: most arithmetic and compare instructions set a 2-bit
* code; a relative branch then tests it through a 4-bit mask (one bit per code
* value. After compare: EQ=8, LT=4, GT=2, and their unions. Branch targets are
* dj_jit_label; relative displacements count HALFWORDS from the branch itself.
*
*   Registers: r0-r15, 64-bit. r15 is the stack pointer; r14 the return addr.
* All encodings verified with llvm-mc (-triple=s390x).
*
*   NAMING CONVENTION:
*     D_JIT_S390X_REG_[name]  - a register operand number (0-15)
*     D_JIT_S390X_CC_[cond]   - a 4-bit branch condition mask
*     d_jit_s390x_emit_*      - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_s390x_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_S390X (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_s390x.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MODULE MARKER
    -------------
2.  REGISTER AND CONDITION-MASK NUMBERS
    -----------------------------------
3.  INSTRUCTION EMITTERS
    --------------------
    1.  Register moves, load-and-test, complement, sign/zero extend
    2.  Load immediate / address
    3.  Arithmetic (two-operand: r1 = r1 op r2)
    4.  Divide (dividend in the r1:r1+1 even/odd pair; r1 must be even)
    5.  Logical (two-operand: r1 = r1 op r2; immediates act on low 32 bits)
    6.  Shifts (count is a 6-bit immediate; b=0 so no register amount)
    7.  Compare (sets condition code; register and immediate)
    8.  Storage: RX forms, 12-bit UNSIGNED displacement (0..4095)
    9.  Storage: RXY forms, 20-bit SIGNED displacement
    10. Control transfer (displacements in halfwords from the branch)
    11. Diagnostics
*/

#ifndef DJINTERP_C_JIT_S390X_H
#define DJINTERP_C_JIT_S390X_H 1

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
// D_JIT_S390X_ENCODING
//   feature: 1, indicating the s390x encoder is available.
#ifndef D_JIT_S390X_ENCODING
    #define D_JIT_S390X_ENCODING 1
#endif  // D_JIT_S390X_ENCODING


//==============================================================================
// 2.  REGISTER AND CONDITION-MASK NUMBERS
//==============================================================================
//   The 16 general registers, 64-bit. r15 is the stack pointer and r14 the
// return address by convention; as an address base or index, r0 means zero.

// D_JIT_S390X_REG_R0
//   constant: general register r0's number.
#define D_JIT_S390X_REG_R0      0

// D_JIT_S390X_REG_R1
//   constant: general register r1's number.
#define D_JIT_S390X_REG_R1      1

// D_JIT_S390X_REG_R2
//   constant: general register r2's number.
#define D_JIT_S390X_REG_R2      2

// D_JIT_S390X_REG_R3
//   constant: general register r3's number.
#define D_JIT_S390X_REG_R3      3

// D_JIT_S390X_REG_R4
//   constant: general register r4's number.
#define D_JIT_S390X_REG_R4      4

// D_JIT_S390X_REG_R5
//   constant: general register r5's number.
#define D_JIT_S390X_REG_R5      5

// D_JIT_S390X_REG_R6
//   constant: general register r6's number.
#define D_JIT_S390X_REG_R6      6

// D_JIT_S390X_REG_R7
//   constant: general register r7's number.
#define D_JIT_S390X_REG_R7      7

// D_JIT_S390X_REG_R8
//   constant: general register r8's number.
#define D_JIT_S390X_REG_R8      8

// D_JIT_S390X_REG_R9
//   constant: general register r9's number.
#define D_JIT_S390X_REG_R9      9

// D_JIT_S390X_REG_R10
//   constant: general register r10's number.
#define D_JIT_S390X_REG_R10     10

// D_JIT_S390X_REG_R11
//   constant: general register r11's number.
#define D_JIT_S390X_REG_R11     11

// D_JIT_S390X_REG_R12
//   constant: general register r12's number.
#define D_JIT_S390X_REG_R12     12

// D_JIT_S390X_REG_R13
//   constant: general register r13's number.
#define D_JIT_S390X_REG_R13     13

// D_JIT_S390X_REG_R14
//   constant: general register r14's number; also named D_JIT_S390X_REG_RA.
#define D_JIT_S390X_REG_R14     14

// D_JIT_S390X_REG_R15
//   constant: general register r15's number; also named D_JIT_S390X_REG_SP.
#define D_JIT_S390X_REG_R15     15

// D_JIT_S390X_REG_SP
//   constant: the stack pointer of the ELF ABI: r15.
#define D_JIT_S390X_REG_SP     15

// D_JIT_S390X_REG_RA
//   constant: the return address of the ELF ABI: r14.
#define D_JIT_S390X_REG_RA     14

// branch condition masks (bit per condition code: CC0=8 CC1=4 CC2=2 CC3=1)
//   After a compare, CC0 = equal, CC1 = low (<), CC2 = high (>).

// D_JIT_S390X_CC_EQ
//   constant: the branch mask of a brc taken on equal.
#define D_JIT_S390X_CC_EQ     0x8

// D_JIT_S390X_CC_NE
//   constant: the branch mask of a brc taken on not equal.
#define D_JIT_S390X_CC_NE     0x7

// D_JIT_S390X_CC_LT
//   constant: the branch mask of a brc taken on low.
#define D_JIT_S390X_CC_LT     0x4

// D_JIT_S390X_CC_GT
//   constant: the branch mask of a brc taken on high.
#define D_JIT_S390X_CC_GT     0x2

// D_JIT_S390X_CC_LE
//   constant: the branch mask of a brc taken on low or equal.
#define D_JIT_S390X_CC_LE     0xC

// D_JIT_S390X_CC_GE
//   constant: the branch mask of a brc taken on high or equal.
#define D_JIT_S390X_CC_GE     0xA

// D_JIT_S390X_CC_ALWAYS
//   constant: the branch mask of a brc taken on always.
#define D_JIT_S390X_CC_ALWAYS 0xF


//==============================================================================
// 3.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands and emits one 2-, 4-, or 6-byte big-endian
// instruction. Two-operand arithmetic accumulates into r1 (r1 = r1 op r2).
// Immediate widths: 'hi' forms take a signed 16-bit value, 'fi' forms a
// 32-bit value; load_imm synthesizes any 64-bit constant. Returns 0 on
// success, -1 on a register, immediate-range, displacement, or branch-range
// error.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 3.1    Register moves, load-and-test, complement, sign/zero extend
//------------------------------------------------------------------------------
/**
 * @brief Emits lr r1, r2 - copy r2 to r1 (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits lgr r1, r2 - copy (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits lgfr r1, r2 - sign-extend r2[32] into r1 (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits llgfr r1, r2 - zero-extend r2[32] into r1 (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_llgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits ltr r1, r2 - copy and set condition code (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ltr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits ltgr r1, r2 - copy and set condition code (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ltgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits lcr r1, r2 - load complement -r2 into r1 (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lcr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits lcgr r1, r2 - load complement -r2 into r1 (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lcgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

// 3.2    Load immediate / address
//------------------------------------------------------------------------------
/**
 * @brief Emits lhi r1, imm - load signed 16-bit immediate (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lhi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits lghi r1, imm - load signed 16-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits lgfi r1, imm - load signed 32-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lgfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Loads any 64-bit constant into r1 - lghi when it fits 16 bits, lgfi
 *        when it fits 32, else iihf+iilf.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_load_imm(
    dj_jit_buffer* _buf,
    int            _r1,
    int64_t        _imm
);

/**
 * @brief Emits larl r1, _target - load the address of _target (PC-relative
 *        long, halfword displacement) into r1.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _r1      the r1 register, 0 to 15.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_larl(
    dj_jit_buffer* _buf,
    int            _r1,
    dj_jit_label*  _target
);

// 3.3    Arithmetic (two-operand: r1 = r1 op r2)
//------------------------------------------------------------------------------
/**
 * @brief Emits ar r1, r2 - add (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ar(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits agr r1, r2 - add (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_agr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits sr r1, r2 - subtract (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits sgr r1, r2 - subtract (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits msr r1, r2 - multiply (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_msr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits msgr r1, r2 - multiply (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_msgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits msgfr r1, r2 - multiply r1 by r2[32] (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_msgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits ahi r1, imm - add signed 16-bit immediate (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ahi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits aghi r1, imm - add signed 16-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_aghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits afi r1, imm - add signed 32-bit immediate (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_afi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits agfi r1, imm - add signed 32-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_agfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits mhi r1, imm - multiply by signed 16-bit immediate (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_mhi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits mghi r1, imm - multiply by signed 16-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_mghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

// 3.4    Divide (dividend in the r1:r1+1 even/odd pair; r1 must be even)
//------------------------------------------------------------------------------
/**
 * @brief Emits dsgr r1, r2 - signed 64-bit: r1<-remainder, r1+1<-quotient of
 *        (r1:r1+1)/r2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_dsgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits dsgfr r1, r2 - signed 64/32-bit: divide r1+1 by r2[32].
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_dsgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits dlgr r1, r2 - unsigned 64-bit divide of the r1:r1+1 pair by r2.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_dlgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

// 3.5    Logical (two-operand: r1 = r1 op r2; immediates act on low 32 bits)
//------------------------------------------------------------------------------
/**
 * @brief Emits nr r1, r2 - AND (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_nr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits ngr r1, r2 - AND (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ngr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits or r1, r2 - OR (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_or(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits ogr r1, r2 - OR (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ogr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits xr r1, r2 - XOR (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_xr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits xgr r1, r2 - XOR (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_xgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits nilf r1, imm - AND low 32 bits with a 32-bit mask.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_nilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
);

/**
 * @brief Emits oilf r1, imm - OR low 32 bits with a 32-bit mask.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_oilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
);

/**
 * @brief Emits xilf r1, imm - XOR low 32 bits with a 32-bit mask.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_xilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
);

/**
 * @brief Emits iihf r1, imm - insert a 32-bit value into the high 32 bits.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_iihf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
);

/**
 * @brief Emits iilf r1, imm - insert a 32-bit value into the low 32 bits.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_iilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
);

// 3.6    Shifts (count is a 6-bit immediate; b=0 so no register amount)
//------------------------------------------------------------------------------
/**
 * @brief Emits sll r1, count - shift left logical (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sll(
    dj_jit_buffer* _buf,
    int            _r1,
    unsigned       _count
);

/**
 * @brief Emits srl r1, count - shift right logical (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_srl(
    dj_jit_buffer* _buf,
    int            _r1,
    unsigned       _count
);

/**
 * @brief Emits sra r1, count - shift right arithmetic (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sra(
    dj_jit_buffer* _buf,
    int            _r1,
    unsigned       _count
);

/**
 * @brief Emits sllg r1, r3, count - shift left logical (64-bit) (r1 <- r3
 *        shifted).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _r3     the r3 register, 0 to 15.
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sllg(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r3,
    unsigned       _count
);

/**
 * @brief Emits srlg r1, r3, count - shift right logical (64-bit) (r1 <- r3
 *        shifted).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _r3     the r3 register, 0 to 15.
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_srlg(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r3,
    unsigned       _count
);

/**
 * @brief Emits srag r1, r3, count - shift right arithmetic (64-bit) (r1 <- r3
 *        shifted).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _r3     the r3 register, 0 to 15.
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_srag(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r3,
    unsigned       _count
);

// 3.7    Compare (sets condition code; register and immediate)
//------------------------------------------------------------------------------
/**
 * @brief Emits cr r1, r2 - compare signed (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_cr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits cgr r1, r2 - compare signed (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_cgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits clr r1, r2 - compare unsigned (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_clr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits clgr r1, r2 - compare unsigned (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_clgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits chi r1, imm - compare with signed 16-bit immediate (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_chi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits cghi r1, imm - compare with signed 16-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_cghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits cfi r1, imm - compare with signed 32-bit immediate (32-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_cfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

/**
 * @brief Emits cgfi r1, imm - compare with signed 32-bit immediate (64-bit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_cgfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
);

// 3.8    Storage: RX forms, 12-bit UNSIGNED displacement (0..4095)
//------------------------------------------------------------------------------
/**
 * @brief Emits l r1, disp(index, base) - load r1 (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_l(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits st r1, disp(index, base) - store r1 (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_st(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits a r1, disp(index, base) - add storage to r1 (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_a(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits s r1, disp(index, base) - subtract storage (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_s(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits c r1, disp(index, base) - compare r1 with storage (32-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_c(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits la r1, disp(index, base) - load the address disp(index,base)
 *        into r1.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_la(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

// 3.9    Storage: RXY forms, 20-bit SIGNED displacement
//------------------------------------------------------------------------------
/**
 * @brief Emits lg r1, disp(index, base) - load r1 (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits stg r1, disp(index, base) - store r1 (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_stg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits ag r1, disp(index, base) - add storage to r1 (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ag(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits sg r1, disp(index, base) - subtract storage (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits cg r1, disp(index, base) - compare r1 with storage (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_cg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits ly r1, disp(index, base) - load r1 (32-bit, long displacement).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_ly(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits sty r1, disp(index, base) - store r1 (32-bit, long
 *        displacement).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_sty(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits lay r1, disp(index, base) - load the address disp(index,base)
 *        into r1.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lay(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits lgf r1, disp(index, base) - load and sign-extend storage[32]
 *        into r1 (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_lgf(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

/**
 * @brief Emits llgf r1, disp(index, base) - load and zero-extend storage[32]
 *        into r1 (64-bit).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _r1     the r1 register, 0 to 15.
 * @param[in]     _disp   the displacement.
 * @param[in]     _index  the index register of the address, 0 for none.
 * @param[in]     _base   the base register of the address, 0 for none.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_llgf(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
);

// 3.10   Control transfer (displacements in halfwords from the branch)
//------------------------------------------------------------------------------
/**
 * @brief Emits brc mask, _target - branch relative on condition (+/-64 KB).
 *        mask is a D_JIT_S390X_CC_* value; the named wrappers cover the usual
 *        conditions.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _mask    the branch mask, a D_JIT_S390X_CC_* value.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_brc(
    dj_jit_buffer* _buf,
    unsigned       _mask,
    dj_jit_label*  _target
);

/**
 * @brief Emits brcl mask, _target - branch relative on condition long (+/-4
 *        GB).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _mask    the branch mask, a D_JIT_S390X_CC_* value.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_brcl(
    dj_jit_buffer* _buf,
    unsigned       _mask,
    dj_jit_label*  _target
);

/**
 * @brief Emits je _target - brc, branch if equal.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_je(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jne _target - brc, branch if not equal.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_jne(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jlt _target - brc, branch if less.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_jlt(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jgt _target - brc, branch if greater.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_jgt(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jle _target - brc, branch if less or equal.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_jle(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jge _target - brc, branch if greater or equal.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_jge(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jmp _target - brc, branch if unconditionally.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_jmp(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits brasl r1, _target - branch relative and save (call); the return
 *        address lands in r1.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _r1      the r1 register, 0 to 15.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_s390x_emit_brasl(
    dj_jit_buffer* _buf,
    int            _r1,
    dj_jit_label*  _target
);

/**
 * @brief Emits basr r1, r2 - branch and save to the address in r2 (call through
 *        a register).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r1   the r1 register, 0 to 15.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_basr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
);

/**
 * @brief Emits bcr mask, r2 - branch on condition to the address in r2.
 *
 * @param[in,out] _buf   the buffer the instruction is appended to.
 * @param[in]     _mask  the branch mask, a D_JIT_S390X_CC_* value.
 * @param[in]     _r2    the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_bcr(
    dj_jit_buffer* _buf,
    unsigned       _mask,
    int            _r2
);

/**
 * @brief Emits br r2 - unconditional branch to r2 (bcr 15, r2); with r14, the
 *        standard return.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _r2   the r2 register, 0 to 15.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_br(
    dj_jit_buffer* _buf,
    int            _r2
);

/**
 * @brief Emits nop (bcr 0, 0 = 0x0700).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_s390x_emit_nop(
    dj_jit_buffer* _buf
);

// 3.11   Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the reg register, 0 to 15.
 * @return the register name ("%r0".."%r15") or "?".
 */
const char*
d_jit_s390x_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_S390X_H
