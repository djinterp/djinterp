/*******************************************************************************
* djinterp [jit]                                                     jit_sparc.h
*
* djinterp SPARC (V8 / V9) JIT encoder (fixed-width 32-bit, big-endian words):
*   The SPARC half of the djinterp JIT. As with the other RISC targets, the V8
* (32-bit) base encodings are valid on V9 (64-bit); V9 adds instructions
* - ldx/stx, the 64-bit shifts sllx/srlx/srax, mulx/udivx/sdivx - isolated
* in section L. So one module serves both; do not emit section-L forms for a
* pure V8 target.
*
*   BIG-ENDIAN: SPARC instructions are always big-endian, so this module emits
* each word most-significant-byte first (independent of the host and of the
* buffer's little-endian primitives). This is the first big-endian target.
*
*   BRANCH DELAY SLOTS: like MIPS, every control transfer (branch, call, jmpl)
* has a delay slot - the next instruction always executes. These emitters emit
* only the transfer word; the caller MUST follow each with a delay-slot
* instruction (emit_nop, or a useful one). Nothing is auto-inserted.
* Unlike MIPS, a SPARC branch displacement is relative to the branch itself.
*
*   CONDITION MODEL: arithmetic 'cc' forms (addcc, subcc, ...) set the integer
* condition codes; a Bicc branch then tests them. cmp is subcc to %g0. V9 also
* has %xcc (64-bit) codes, reached through the BPcc branch (bpcc, section L).
*
*   Three instruction formats: 1 (call, 30-bit disp), 2 (sethi and branches),
* 3 (everything else: op=10 arithmetic, op=11 loads/stores; a register or a
* 13-bit signed immediate). Register forms place the destination LAST in SPARC
* mnemonics; this API takes it first, as the other djinterp encoders do. Branch
* targets are dj_jit_label. Encodings verified via llvm-mc (sparc / sparcv9).
*
*   Registers: %g0-%g7 (0-7), %o0-%o7 (8-15), %l0-%l7 (16-23), %i0-%i7 (24-31);
* %g0 reads as 0. %sp is %o6, %fp is %i6. Return address is in %o7 (leaf, retl)
* or %i7 (after save, ret).
*
*   NAMING CONVENTION:
*     D_JIT_SPARC_REG_[name]  - a register operand number (0-31)
*     D_JIT_SPARC_COND_[cc]   - a 4-bit branch condition
*     D_JIT_SPARC_CC_[icc|xcc]- the condition-code bank for a V9 BPcc branch
*     d_jit_sparc_emit_*      - pack and emit one instruction
*
*   Requires:  jit.h (dj_jit_buffer, the emit primitives, the label facility).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_sparc_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_SPARC32 or D_ENV_JIT_TARGET_SPARC64 (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_sparc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MODULE MARKER
    -------------
2.  REGISTER, CONDITION, AND CC NUMBERS
    -----------------------------------
3.  INSTRUCTION EMITTERS
    --------------------
    1.  Integer arithmetic / logical, register form (op=10)
    2.  Arithmetic / logical, immediate form (13-bit signed)
    3.  Shifts (32-bit): register and immediate (shcnt 0-31)
    4.  Multiply / divide (V8; result uses %y - see rd_y / wr_yi)
    5.  Sethi / high-and-low immediate load
    6.  Loads / stores (immediate addressing: [rs1 + simm13])
    7.  Control transfer (each needs a delay slot)
    8.  Register-window and pseudo-instructions
    9.  V9-ONLY (invalid on a pure 32-bit V8 target)
    10. Diagnostics
*/

#ifndef DJINTERP_C_JIT_SPARC_H
#define DJINTERP_C_JIT_SPARC_H 1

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
// D_JIT_SPARC_ENCODING
//   feature: 1, indicating the SPARC encoder is available.
#ifndef D_JIT_SPARC_ENCODING
    #define D_JIT_SPARC_ENCODING 1
#endif  // D_JIT_SPARC_ENCODING


//==============================================================================
// 2.  REGISTER, CONDITION, AND CC NUMBERS
//==============================================================================
//   The 32 integer registers by window name. %g0 always reads as 0; writes to
// it are discarded. %sp/%fp and the return-address regs have aliases.

// D_JIT_SPARC_REG_G0
//   constant: global register %g0's number.
#define D_JIT_SPARC_REG_G0      0

// D_JIT_SPARC_REG_G1
//   constant: global register %g1's number.
#define D_JIT_SPARC_REG_G1      1

// D_JIT_SPARC_REG_G2
//   constant: global register %g2's number.
#define D_JIT_SPARC_REG_G2      2

// D_JIT_SPARC_REG_G3
//   constant: global register %g3's number.
#define D_JIT_SPARC_REG_G3      3

// D_JIT_SPARC_REG_G4
//   constant: global register %g4's number.
#define D_JIT_SPARC_REG_G4      4

// D_JIT_SPARC_REG_G5
//   constant: global register %g5's number.
#define D_JIT_SPARC_REG_G5      5

// D_JIT_SPARC_REG_G6
//   constant: global register %g6's number.
#define D_JIT_SPARC_REG_G6      6

// D_JIT_SPARC_REG_G7
//   constant: global register %g7's number.
#define D_JIT_SPARC_REG_G7      7

// D_JIT_SPARC_REG_O0
//   constant: out register %o0's number.
#define D_JIT_SPARC_REG_O0      8

// D_JIT_SPARC_REG_O1
//   constant: out register %o1's number.
#define D_JIT_SPARC_REG_O1      9

// D_JIT_SPARC_REG_O2
//   constant: out register %o2's number.
#define D_JIT_SPARC_REG_O2      10

// D_JIT_SPARC_REG_O3
//   constant: out register %o3's number.
#define D_JIT_SPARC_REG_O3      11

// D_JIT_SPARC_REG_O4
//   constant: out register %o4's number.
#define D_JIT_SPARC_REG_O4      12

// D_JIT_SPARC_REG_O5
//   constant: out register %o5's number.
#define D_JIT_SPARC_REG_O5      13

// D_JIT_SPARC_REG_O6
//   constant: out register %o6's number; also named D_JIT_SPARC_REG_SP.
#define D_JIT_SPARC_REG_O6      14

// D_JIT_SPARC_REG_O7
//   constant: out register %o7's number; also named D_JIT_SPARC_REG_RA_LEAF.
#define D_JIT_SPARC_REG_O7      15

// D_JIT_SPARC_REG_L0
//   constant: local register %l0's number.
#define D_JIT_SPARC_REG_L0      16

// D_JIT_SPARC_REG_L1
//   constant: local register %l1's number.
#define D_JIT_SPARC_REG_L1      17

// D_JIT_SPARC_REG_L2
//   constant: local register %l2's number.
#define D_JIT_SPARC_REG_L2      18

// D_JIT_SPARC_REG_L3
//   constant: local register %l3's number.
#define D_JIT_SPARC_REG_L3      19

// D_JIT_SPARC_REG_L4
//   constant: local register %l4's number.
#define D_JIT_SPARC_REG_L4      20

// D_JIT_SPARC_REG_L5
//   constant: local register %l5's number.
#define D_JIT_SPARC_REG_L5      21

// D_JIT_SPARC_REG_L6
//   constant: local register %l6's number.
#define D_JIT_SPARC_REG_L6      22

// D_JIT_SPARC_REG_L7
//   constant: local register %l7's number.
#define D_JIT_SPARC_REG_L7      23

// D_JIT_SPARC_REG_I0
//   constant: in register %i0's number.
#define D_JIT_SPARC_REG_I0      24

// D_JIT_SPARC_REG_I1
//   constant: in register %i1's number.
#define D_JIT_SPARC_REG_I1      25

// D_JIT_SPARC_REG_I2
//   constant: in register %i2's number.
#define D_JIT_SPARC_REG_I2      26

// D_JIT_SPARC_REG_I3
//   constant: in register %i3's number.
#define D_JIT_SPARC_REG_I3      27

// D_JIT_SPARC_REG_I4
//   constant: in register %i4's number.
#define D_JIT_SPARC_REG_I4      28

// D_JIT_SPARC_REG_I5
//   constant: in register %i5's number.
#define D_JIT_SPARC_REG_I5      29

// D_JIT_SPARC_REG_I6
//   constant: in register %i6's number; also named D_JIT_SPARC_REG_FP.
#define D_JIT_SPARC_REG_I6      30

// D_JIT_SPARC_REG_I7
//   constant: in register %i7's number; also named D_JIT_SPARC_REG_RA.
#define D_JIT_SPARC_REG_I7      31

// aliases

// D_JIT_SPARC_REG_SP
//   constant: %sp, the stack pointer: %o6.
#define D_JIT_SPARC_REG_SP      14

// D_JIT_SPARC_REG_FP
//   constant: %fp, the frame pointer: %i6.
#define D_JIT_SPARC_REG_FP      30

// D_JIT_SPARC_REG_RA_LEAF
//   constant: the return address of a leaf routine, which keeps its caller's
// window: %o7.
#define D_JIT_SPARC_REG_RA_LEAF 15

// D_JIT_SPARC_REG_RA
//   constant: the return address once a routine has its own window (after
// save): %i7.
#define D_JIT_SPARC_REG_RA      31

// branch conditions (integer)

// D_JIT_SPARC_COND_A
//   constant: the cond field of a Bicc or BPcc that branches on always.
#define D_JIT_SPARC_COND_A     0x8

// D_JIT_SPARC_COND_N
//   constant: the cond field of a Bicc or BPcc that branches on never.
#define D_JIT_SPARC_COND_N     0x0

// D_JIT_SPARC_COND_NE
//   constant: the cond field of a Bicc or BPcc that branches on not equal.
#define D_JIT_SPARC_COND_NE    0x9

// D_JIT_SPARC_COND_E
//   constant: the cond field of a Bicc or BPcc that branches on equal.
#define D_JIT_SPARC_COND_E     0x1

// D_JIT_SPARC_COND_G
//   constant: the cond field of a Bicc or BPcc that branches on signed greater.
#define D_JIT_SPARC_COND_G     0xA

// D_JIT_SPARC_COND_LE
//   constant: the cond field of a Bicc or BPcc that branches on signed less or
// equal.
#define D_JIT_SPARC_COND_LE    0x2

// D_JIT_SPARC_COND_GE
//   constant: the cond field of a Bicc or BPcc that branches on signed greater
// or equal.
#define D_JIT_SPARC_COND_GE    0xB

// D_JIT_SPARC_COND_L
//   constant: the cond field of a Bicc or BPcc that branches on signed less.
#define D_JIT_SPARC_COND_L     0x3

// D_JIT_SPARC_COND_GU
//   constant: the cond field of a Bicc or BPcc that branches on unsigned
// greater.
#define D_JIT_SPARC_COND_GU    0xC

// D_JIT_SPARC_COND_LEU
//   constant: the cond field of a Bicc or BPcc that branches on unsigned less
// or equal.
#define D_JIT_SPARC_COND_LEU   0x4

// D_JIT_SPARC_COND_GEU
//   constant: the cond field of a Bicc or BPcc that branches on unsigned
// greater or equal (carry clear).
#define D_JIT_SPARC_COND_GEU   0xD

// D_JIT_SPARC_COND_LU
//   constant: the cond field of a Bicc or BPcc that branches on unsigned less
// (carry set).
#define D_JIT_SPARC_COND_LU    0x5

// D_JIT_SPARC_COND_POS
//   constant: the cond field of a Bicc or BPcc that branches on positive.
#define D_JIT_SPARC_COND_POS   0xE

// D_JIT_SPARC_COND_NEG
//   constant: the cond field of a Bicc or BPcc that branches on negative.
#define D_JIT_SPARC_COND_NEG   0x6

// D_JIT_SPARC_COND_VC
//   constant: the cond field of a Bicc or BPcc that branches on overflow clear.
#define D_JIT_SPARC_COND_VC    0xF

// D_JIT_SPARC_COND_VS
//   constant: the cond field of a Bicc or BPcc that branches on overflow set.
#define D_JIT_SPARC_COND_VS    0x7

// condition-code bank for V9 BPcc

// D_JIT_SPARC_CC_ICC
//   constant: the cc field of a BPcc that tests the 32-bit condition codes,
// icc.
#define D_JIT_SPARC_CC_ICC    0

// D_JIT_SPARC_CC_XCC
//   constant: the cc field of a BPcc that tests the 64-bit condition codes,
// xcc.
#define D_JIT_SPARC_CC_XCC    2


//==============================================================================
// 3.  INSTRUCTION EMITTERS
//==============================================================================
//   Each packs its operands and emits one 32-bit big-endian word. The
// destination register is the first argument (SPARC mnemonics write it last).
// Immediate ALU/memory forms take a signed 13-bit value; sethi takes 22 bits.
// Returns 0 on success, -1 on an emit, immediate-range, or branch-range error.
// Remember the delay slot after every branch, call, and jmpl.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 3.1    Integer arithmetic / logical, register form (op=10)
//------------------------------------------------------------------------------
/**
 * @brief Emits add rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_add(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits addcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_addcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits addx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_addx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits addxcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_addxcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sub rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_sub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits subcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_subcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits subx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_subx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits subxcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_subxcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits and rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_and(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits andcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_andcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits andn rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_andn(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits andncc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_andncc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits or rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_or(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits orcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_orcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits orn rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_orn(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits orncc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_orncc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits xor rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_xor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits xorcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_xorcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits xnor rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_xnor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits xnorcc rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_xnorcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

// 3.2    Arithmetic / logical, immediate form (13-bit signed)
//------------------------------------------------------------------------------
/**
 * @brief Emits add rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_addi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits sub rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_subi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits and rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_andi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits or rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_ori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits xor rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_xori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits addcc rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_addcci(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits subcc rs1, #imm, rd (signed 13-bit).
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
d_jit_sparc_emit_subcci(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

// 3.3    Shifts (32-bit): register and immediate (shcnt 0-31)
//------------------------------------------------------------------------------
/**
 * @brief Emits sll rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_sll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sll rs1, #shcnt, rd (shcnt 0-31).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shcnt  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_slli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
);

/**
 * @brief Emits srl rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_srl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits srl rs1, #shcnt, rd (shcnt 0-31).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shcnt  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_srli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
);

/**
 * @brief Emits sra rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_sra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sra rs1, #shcnt, rd (shcnt 0-31).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shcnt  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_srai(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
);

// 3.4    Multiply / divide (V8; result uses %y - see rd_y / wr_yi)
//------------------------------------------------------------------------------
/**
 * @brief Emits umul rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_umul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits smul rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_smul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits udiv rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_udiv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sdiv rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_sdiv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits rd %y, rd (read the Y register, e.g. umul high word).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_rd_y(
    dj_jit_buffer* _buf,
    int            _rd
);

/**
 * @brief Emits wr rs1, #imm, %y (set Y, e.g. before udiv/sdiv).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_wr_yi(
    dj_jit_buffer* _buf,
    int            _rs1,
    int32_t        _imm
);

// 3.5    Sethi / high-and-low immediate load
//------------------------------------------------------------------------------
/**
 * @brief Emits sethi #imm22, rd (rd[31:10] = imm22, rd[9:0] = 0).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _imm22  the 22-bit immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_sethi(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm22
);

/**
 * @brief Loads a 32-bit immediate into rd: a single or (mov) when it fits 13
 *        bits, a single sethi when the low 10 bits are 0, else sethi+or.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_set(
    dj_jit_buffer* _buf,
    int            _rd,
    int32_t        _imm
);

// 3.6    Loads / stores (immediate addressing: [rs1 + simm13])
//------------------------------------------------------------------------------
/**
 * @brief Emits ldub [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_ldub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits ldsb [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_ldsb(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits lduh [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_lduh(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits ldsh [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_ldsh(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits ld [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_ld(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits stb rd, [rs1+imm] (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_stb(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits sth rd, [rs1+imm] (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_sth(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits st rd, [rs1+imm] (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_st(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

// 3.7    Control transfer (each needs a delay slot)
//------------------------------------------------------------------------------
/**
 * @brief Emits Bicc cond, _target - branch on icc (+/-8 MB). cond is a
 *        D_JIT_SPARC_COND_* value; the named wrappers below cover the common
 *        ones.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _cond    the condition, a D_JIT_SPARC_COND_* value.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bicc(
    dj_jit_buffer* _buf,
    unsigned       _cond,
    dj_jit_label*  _target
);

/**
 * @brief Emits ba _target (branch if always).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_ba(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits be _target (branch if equal).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_be(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bne _target (branch if not equal).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bne(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bl _target (branch if less).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits ble _target (branch if less or equal).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_ble(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bg _target (branch if greater).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bg(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bge _target (branch if greater or equal).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bge(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bgu _target (branch if greater unsigned).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bgu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bleu _target (branch if less-equal unsigned).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bleu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits bgeu _target (branch if gtr-equal unsigned).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bgeu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits blu _target (branch if less unsigned).
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_blu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits call _target - PC-relative call (30-bit word disp); %o7 = return
 *        address.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_call(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jmpl rs1 + #imm, rd - jump and link (rd = return address).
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
d_jit_sparc_emit_jmpl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits ret - return from a non-leaf routine (jmpl %i7+8, %g0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_ret(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits retl - return from a leaf routine (jmpl %o7+8, %g0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_retl(
    dj_jit_buffer* _buf
);

// 3.8    Register-window and pseudo-instructions
//------------------------------------------------------------------------------
/**
 * @brief Emits save rs1, #imm, rd - open a register window (e.g. save %sp,
 *        -framesize, %sp).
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
d_jit_sparc_emit_save_i(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits restore - close the register window (restore %g0,%g0,%g0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_restore(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits nop (sethi 0, %g0 = 0x01000000).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_nop(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits mov rs, rd - move register (or %g0, rs, rd).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rd   the rd register, 0 to 31.
 * @param[in]     _rs   the rs register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_mov(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
);

/**
 * @brief Emits cmp rs1, rs2 - compare (subcc rs1, rs2, %g0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _rs2  the rs2 register, 0 to 31.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_cmp(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits cmp rs1, #imm - compare with a signed 13-bit immediate.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rs1  the rs1 register, 0 to 31.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_cmpi(
    dj_jit_buffer* _buf,
    int            _rs1,
    int32_t        _imm
);

// 3.9    V9-ONLY (invalid on a pure 32-bit V8 target)
//------------------------------------------------------------------------------
/**
 * @brief Emits ldsw [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_ldsw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits ldx [rs1+imm], rd (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_ldx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits stx rd, [rs1+imm] (immediate offset, signed 13-bit).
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
d_jit_sparc_emit_stx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
);

/**
 * @brief Emits sllx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_sllx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sllx rs1, #shcnt, rd (shcnt 0-63).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shcnt  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_sllxi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
);

/**
 * @brief Emits srlx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_srlx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits srlx rs1, #shcnt, rd (shcnt 0-63).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shcnt  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_srlxi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
);

/**
 * @brief Emits srax rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_srax(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits srax rs1, #shcnt, rd (shcnt 0-63).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _rd     the rd register, 0 to 31.
 * @param[in]     _rs1    the rs1 register, 0 to 31.
 * @param[in]     _shcnt  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_sparc_emit_sraxi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
);

/**
 * @brief Emits mulx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_mulx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits udivx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_udivx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits sdivx rs1, rs2, rd (rd is written last).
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
d_jit_sparc_emit_sdivx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
);

/**
 * @brief Emits BPcc cond, cc, _target - V9 branch with prediction (+/-1 MB).
 *
 * @note _cc selects %icc or %xcc (the 64-bit codes); predicted taken.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _cond    the condition, a D_JIT_SPARC_COND_* value.
 * @param[in]     _cc      the condition codes tested, D_JIT_SPARC_CC_ICC or
 *                         D_JIT_SPARC_CC_XCC.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_sparc_emit_bpcc(
    dj_jit_buffer* _buf,
    unsigned       _cond,
    int            _cc,
    dj_jit_label*  _target
);

// 3.10   Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the reg register, 0 to 31.
 * @return the register name ("%g0".."%i7") or "?".
 */
const char*
d_jit_sparc_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_SPARC_H
