/*******************************************************************************
* djinterp [jit]                                                       jit_x86.h
*
* djinterp x86 (32-bit) JIT encoder (byte constants + instruction emitters):
*   The IA-32 half of the djinterp JIT, parallel to jit_x64.h but for 32-bit
* protected mode. There is no REX prefix; register operands are the eight
* classic 32-bit registers, and the emitters follow the cdecl convention
* (integer arguments on the stack, result in EAX). Opcode bytes are shared with
* x86-64 where the encoding is identical; this header states them independently
* so the module stands alone. Every literal was verified against `as --32`.
*
*   HOST-INDEPENDENT constants; the emitter FUNCTIONS produce 32-bit code and
* are meaningful on a 32-bit target - consult D_ENV_JIT_TARGET_X86.
*
*   NAMING CONVENTION:
*     D_JIT_X86_OP_[MNEMONIC] / _PFX_[NAME] / _MOD_* / _SIB_* / _REG_[NAME]
*     D_JIT_X86_CC_[COND]     - condition-code (tttn) value
*     D_JIT_X86_SEQ_[NAME]    - complete, comma-separated byte sequence
*     d_jit_x86_emit_*        - write an encoded instruction into a buffer
*
*   Requires:  jit.h (the dj_jit_buffer type and emit primitives).
*
* HOW TO USE
* ----------
*   Emit into a dj_jit_buffer from jit.h with the d_jit_x86_emit_* functions,
* each of which returns 0, or -1 when it cannot encode or place the instruction;
* then finalize the buffer, and call what it holds only where
* D_ENV_JIT_TARGET_X86 (env_jit.h) is 1.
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
* path:      /inc/djinterp/modules/jit/c/jit_x86.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MODULE MARKER
    -------------
2.  LEGACY / MANDATORY PREFIXES
    ---------------------------
3.  MODR/M AND SIB FIELDS
    ---------------------
    1.  Mod field (bits 7-6)
    2.  Rm-field special encodings
    3.  SIB scale field and special index/base
4.  REGISTER OPERAND NUMBERS
    ------------------------
5.  ONE-BYTE OPCODES
    ----------------
    1.  Group / immediate opcodes (operation set by the /digit)
6.  TWO-BYTE (0F-MAP) OPCODES
    -------------------------
7.  ALU OPCODES (GROUP-1 IMMEDIATE + REGISTER FORMS)
    ------------------------------------------------
    1.  Group-1 immediate opcodes (operation chosen by the /digit below)
    2.  Register/memory forms: r/m <- r direction (/r). +2 gives r <- r/m.
8.  CONTROL TRANSFER + CONDITION CODES
    ----------------------------------
    1.  Condition codes (tttn) - add to 0x70 (Jcc rel8) or 0x0F80 (Jcc rel32)
9.  COMPLETE BYTE SEQUENCES
    -----------------------
10.  OPERAND MODEL
    -------------
    1.  Operand constructors
    2.  Operation selectors
11.  INSTRUCTION EMITTERS
    --------------------
    1.  Data movement
    2.  Arithmetic / logic
    3.  Stack
    4.  Control flow (branch targets are dj_jit_label; see jit.h)
    5.  Frame + convenience helpers
*/

#ifndef DJINTERP_C_JIT_X86_H
#define DJINTERP_C_JIT_X86_H 1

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
// D_JIT_X86_ENCODING
//   feature: 1, indicating the 32-bit x86 byte-constant table is available.
#ifndef D_JIT_X86_ENCODING
    #define D_JIT_X86_ENCODING 1
#endif  // D_JIT_X86_ENCODING


//==============================================================================
// 2.  LEGACY / MANDATORY PREFIXES
//==============================================================================
//   As on x86-64 minus the segment-base story: in 32-bit mode all six segment
// overrides are usable. 0x66 selects 16-bit operands, 0x67 selects 16-bit
// addresses.

// D_JIT_X86_PFX_OPERAND_SIZE
//   constant: operand-size override (16-bit operands).
#define D_JIT_X86_PFX_OPERAND_SIZE  0x66

// D_JIT_X86_PFX_ADDRESS_SIZE
//   constant: address-size override (16-bit effective address).
#define D_JIT_X86_PFX_ADDRESS_SIZE  0x67

// D_JIT_X86_PFX_LOCK
//   constant: LOCK - atomic read-modify-write on the following memory op.
#define D_JIT_X86_PFX_LOCK          0xF0

// D_JIT_X86_PFX_REPNE
//   constant: REPNE/REPNZ (also a mandatory SSE prefix).
#define D_JIT_X86_PFX_REPNE         0xF2

// D_JIT_X86_PFX_REP
//   constant: REP/REPE/REPZ (also a mandatory SSE prefix).
#define D_JIT_X86_PFX_REP           0xF3

// D_JIT_X86_PFX_SEG_CS
//   constant: CS segment override.
#define D_JIT_X86_PFX_SEG_CS        0x2E

// D_JIT_X86_PFX_SEG_SS
//   constant: SS segment override.
#define D_JIT_X86_PFX_SEG_SS        0x36

// D_JIT_X86_PFX_SEG_DS
//   constant: DS segment override.
#define D_JIT_X86_PFX_SEG_DS        0x3E

// D_JIT_X86_PFX_SEG_ES
//   constant: ES segment override.
#define D_JIT_X86_PFX_SEG_ES        0x26

// D_JIT_X86_PFX_SEG_FS
//   constant: FS segment override.
#define D_JIT_X86_PFX_SEG_FS        0x64

// D_JIT_X86_PFX_SEG_GS
//   constant: GS segment override.
#define D_JIT_X86_PFX_SEG_GS        0x65


//==============================================================================
// 3.  MODR/M AND SIB FIELDS
//==============================================================================
//   Identical layout to x86-64 (there is no REX to extend the fields). The
// special encodings differ in one place: rm=101 with mod=00 is a plain disp32
// absolute address in 32-bit mode (x86-64 reinterprets it as RIP-relative).

// 3.1    Mod field (bits 7-6)
//------------------------------------------------------------------------------
// D_JIT_X86_MOD_INDIRECT
//   constant: ModR/M.mod = [rm] - indirect, no displacement.
#define D_JIT_X86_MOD_INDIRECT  0x00

// D_JIT_X86_MOD_DISP8
//   constant: ModR/M.mod = [rm + disp8] - 8-bit displacement follows.
#define D_JIT_X86_MOD_DISP8     0x01

// D_JIT_X86_MOD_DISP32
//   constant: ModR/M.mod = [rm + disp32] - 32-bit displacement follows.
#define D_JIT_X86_MOD_DISP32    0x02

// D_JIT_X86_MOD_REG
//   constant: ModR/M.mod = rm - operand is the register itself.
#define D_JIT_X86_MOD_REG       0x03

// 3.2    Rm-field special encodings
//------------------------------------------------------------------------------
// D_JIT_X86_RM_SIB
//   constant: rm=100, mod!=11: a SIB byte follows.
#define D_JIT_X86_RM_SIB        0x04

// D_JIT_X86_RM_DISP32
//   constant: rm=101, mod=00: disp32 absolute address.
#define D_JIT_X86_RM_DISP32     0x05

// D_JIT_X86_MODRM
//   macro: compose a ModR/M byte (reg may be a register or /digit).
#ifndef D_JIT_X86_MODRM
    #define D_JIT_X86_MODRM(mod, reg, rm)                                    \
        ( (((mod) & 3) << 6) |                                               \
          (((reg) & 7) << 3) |                                               \
          ((rm) & 7) )
#endif  // D_JIT_X86_MODRM

// 3.3    SIB scale field and special index/base
//------------------------------------------------------------------------------
// D_JIT_X86_SIB_SCALE_1
//   constant: index * 1.
#define D_JIT_X86_SIB_SCALE_1       0x00

// D_JIT_X86_SIB_SCALE_2
//   constant: index * 2.
#define D_JIT_X86_SIB_SCALE_2       0x01

// D_JIT_X86_SIB_SCALE_4
//   constant: index * 4.
#define D_JIT_X86_SIB_SCALE_4       0x02

// D_JIT_X86_SIB_SCALE_8
//   constant: index * 8.
#define D_JIT_X86_SIB_SCALE_8       0x03

// D_JIT_X86_SIB_INDEX_NONE
//   constant: index=100: no index register.
#define D_JIT_X86_SIB_INDEX_NONE    0x04

// D_JIT_X86_SIB_BASE_NONE
//   constant: base=101 with mod=00: no base, disp32 only.
#define D_JIT_X86_SIB_BASE_NONE     0x05

// D_JIT_X86_SIB
//   macro: compose a SIB byte.
#ifndef D_JIT_X86_SIB
    #define D_JIT_X86_SIB(scale, index, base)                                \
        ( (((scale) & 3) << 6) |                                             \
          (((index) & 7) << 3) |                                             \
          ((base) & 7) )
#endif  // D_JIT_X86_SIB


//==============================================================================
// 4.  REGISTER OPERAND NUMBERS
//==============================================================================
//   The eight 32-bit general registers, in the legacy A,C,D,B,SP,BP,SI,DI
// order. The same 3-bit numbers name the 16- and 8-bit registers.

// D_JIT_X86_REG_EAX
//   constant: eax, the accumulator, which holds a call's result: register 0.
#define D_JIT_X86_REG_EAX   0

// D_JIT_X86_REG_ECX
//   constant: ecx, the counter: register 1.
#define D_JIT_X86_REG_ECX   1

// D_JIT_X86_REG_EDX
//   constant: edx, the data register: register 2.
#define D_JIT_X86_REG_EDX   2

// D_JIT_X86_REG_EBX
//   constant: ebx, the base register: register 3.
#define D_JIT_X86_REG_EBX   3

// D_JIT_X86_REG_ESP
//   constant: esp, the stack pointer: register 4.
#define D_JIT_X86_REG_ESP   4

// D_JIT_X86_REG_EBP
//   constant: ebp, the frame pointer: register 5.
#define D_JIT_X86_REG_EBP   5

// D_JIT_X86_REG_ESI
//   constant: esi, the source index: register 6.
#define D_JIT_X86_REG_ESI   6

// D_JIT_X86_REG_EDI
//   constant: edi, the destination index: register 7.
#define D_JIT_X86_REG_EDI   7


//==============================================================================
// 5.  ONE-BYTE OPCODES
//==============================================================================
//   push/pop and the immediate-mov embed the register in the opcode (+rd);
// there is no REX, so only the eight base registers are reachable this way.

// D_JIT_X86_OP_RET
//   constant: near return.
#define D_JIT_X86_OP_RET            0xC3

// D_JIT_X86_OP_RET_IMM16
//   constant: near return, pop imm16 bytes of args (imm16 follows).
#define D_JIT_X86_OP_RET_IMM16      0xC2

// D_JIT_X86_OP_LEAVE
//   constant: tear down stack frame (mov esp,ebp ; pop ebp).
#define D_JIT_X86_OP_LEAVE          0xC9

// D_JIT_X86_OP_NOP
//   constant: one-byte no-op (also XCHG eAX,eAX).
#define D_JIT_X86_OP_NOP            0x90

// D_JIT_X86_OP_INT3
//   constant: breakpoint trap.
#define D_JIT_X86_OP_INT3           0xCC

// D_JIT_X86_OP_HLT
//   constant: halt.
#define D_JIT_X86_OP_HLT            0xF4

// D_JIT_X86_OP_CDQ
//   constant: sign-extend EAX into EDX:EAX.
#define D_JIT_X86_OP_CDQ            0x99

// D_JIT_X86_OP_CWDE
//   constant: sign-extend AX into EAX.
#define D_JIT_X86_OP_CWDE           0x98

// D_JIT_X86_OP_PUSH_R
//   constant: push r32, +rd (0x50 + reg).
#define D_JIT_X86_OP_PUSH_R         0x50

// D_JIT_X86_OP_POP_R
//   constant: pop r32,  +rd (0x58 + reg).
#define D_JIT_X86_OP_POP_R          0x58

// D_JIT_X86_OP_MOV_R_IMM32
//   constant: mov r32, imm32, +rd.
#define D_JIT_X86_OP_MOV_R_IMM32    0xB8

// D_JIT_X86_OP_LEA
//   constant: lea r, m (load effective address).
#define D_JIT_X86_OP_LEA            0x8D

// D_JIT_X86_OP_MOV_RM_R
//   constant: mov r/m, r   (store; /r).
#define D_JIT_X86_OP_MOV_RM_R       0x89

// D_JIT_X86_OP_MOV_R_RM
//   constant: mov r, r/m   (load;  /r).
#define D_JIT_X86_OP_MOV_R_RM       0x8B

// D_JIT_X86_OP_MOV_RM_IMM32
//   constant: mov r/m, imm32, group /0.
#define D_JIT_X86_OP_MOV_RM_IMM32   0xC7

// D_JIT_X86_OP_TEST_RM_R
//   constant: test r/m, r  (/r).
#define D_JIT_X86_OP_TEST_RM_R      0x85

// D_JIT_X86_OP_XCHG_RM_R
//   constant: xchg r/m, r  (/r).
#define D_JIT_X86_OP_XCHG_RM_R      0x87

// 5.1    Group / immediate opcodes (operation set by the /digit)
//------------------------------------------------------------------------------
// D_JIT_X86_OP_GRP3
//   constant: group 3: test/not/neg/mul/imul/div/idiv r/m, by /digit.
#define D_JIT_X86_OP_GRP3           0xF7

// D_JIT_X86_OP_GRP2_IMM8
//   constant: group 2: rotate/shift r/m by imm8 (/digit); count byte follows.
#define D_JIT_X86_OP_GRP2_IMM8      0xC1

// D_JIT_X86_OP_GRP2_1
//   constant: group 2: rotate/shift r/m by 1 (/digit).
#define D_JIT_X86_OP_GRP2_1         0xD1

// D_JIT_X86_OP_GRP2_CL
//   constant: group 2: rotate/shift r/m by CL (/digit).
#define D_JIT_X86_OP_GRP2_CL        0xD3

// D_JIT_X86_OP_POP_RM
//   constant: pop r/m32, group /0.
#define D_JIT_X86_OP_POP_RM         0x8F

// D_JIT_X86_OP_PUSH_IMM32
//   constant: push imm32.
#define D_JIT_X86_OP_PUSH_IMM32     0x68

// D_JIT_X86_OP_PUSH_IMM8
//   constant: push imm8 (sign-extended).
#define D_JIT_X86_OP_PUSH_IMM8      0x6A


//==============================================================================
// 6.  TWO-BYTE (0F-MAP) OPCODES
//==============================================================================

// D_JIT_X86_OP_TWOBYTE
//   constant: two-byte-opcode escape (0F map).
#define D_JIT_X86_OP_TWOBYTE          0x0F

// D_JIT_X86_OP2_UD2
//   constant: 0F 0B: raise #UD.
#define D_JIT_X86_OP2_UD2             0x0B

// D_JIT_X86_OP2_IMUL_RM
//   constant: 0F AF /r: imul r, r/m.
#define D_JIT_X86_OP2_IMUL_RM         0xAF

// D_JIT_X86_OP2_NOP_RM
//   constant: 0F 1F /0: multi-byte NOP form.
#define D_JIT_X86_OP2_NOP_RM          0x1F

// D_JIT_X86_OP2_JCC_REL32
//   constant: 0F 80+cc: jcc rel32.
#define D_JIT_X86_OP2_JCC_REL32       0x80

// D_JIT_X86_OP2_SETCC_RM
//   constant: 0F 90+cc: setcc r/m8.
#define D_JIT_X86_OP2_SETCC_RM        0x90

// D_JIT_X86_OP2_MOVZX_B
//   constant: 0F B6 /r: movzx r, r/m8.
#define D_JIT_X86_OP2_MOVZX_B         0xB6

// D_JIT_X86_OP2_MOVSX_B
//   constant: 0F BE /r: movsx r, r/m8.
#define D_JIT_X86_OP2_MOVSX_B         0xBE

// D_JIT_X86_OP2_MOVZX_W
//   constant: 0F B7 /r: movzx r, r/m16 (zero-extend word).
#define D_JIT_X86_OP2_MOVZX_W         0xB7

// D_JIT_X86_OP2_MOVSX_W
//   constant: 0F BF /r: movsx r, r/m16 (sign-extend word).
#define D_JIT_X86_OP2_MOVSX_W         0xBF


//==============================================================================
// 7.  ALU OPCODES (GROUP-1 IMMEDIATE + REGISTER FORMS)
//==============================================================================
//   Same group-1 immediate encoding and register-form stride as x86-64.

// 7.1    Group-1 immediate opcodes (operation chosen by the /digit below)
//------------------------------------------------------------------------------
// D_JIT_X86_OP_GRP1_RM_IMM8
//   constant: op r/m, imm8  (imm8 sign-extended).
#define D_JIT_X86_OP_GRP1_RM_IMM8     0x83

// D_JIT_X86_OP_GRP1_RM_IMM32
//   constant: op r/m, imm32.
#define D_JIT_X86_OP_GRP1_RM_IMM32    0x81

// D_JIT_X86_OP_GRP1_RM8_IMM8
//   constant: op r/m8, imm8.
#define D_JIT_X86_OP_GRP1_RM8_IMM8    0x80

// group-1 /digit operation selectors

// D_JIT_X86_GRP1_ADD
//   constant: the ModR/M reg digit of add, /0, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_ADD    0

// D_JIT_X86_GRP1_OR
//   constant: the ModR/M reg digit of or, /1, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_OR     1

// D_JIT_X86_GRP1_ADC
//   constant: the ModR/M reg digit of adc, /2, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_ADC    2

// D_JIT_X86_GRP1_SBB
//   constant: the ModR/M reg digit of sbb, /3, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_SBB    3

// D_JIT_X86_GRP1_AND
//   constant: the ModR/M reg digit of and, /4, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_AND    4

// D_JIT_X86_GRP1_SUB
//   constant: the ModR/M reg digit of sub, /5, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_SUB    5

// D_JIT_X86_GRP1_XOR
//   constant: the ModR/M reg digit of xor, /6, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_XOR    6

// D_JIT_X86_GRP1_CMP
//   constant: the ModR/M reg digit of cmp, /7, in the immediate group (0x80,
// 0x81, 0x83).
#define D_JIT_X86_GRP1_CMP    7

// 7.2    Register/memory forms: r/m <- r direction (/r). +2 gives r <- r/m.
//------------------------------------------------------------------------------
// D_JIT_X86_OP_ADD_RM_R
//   constant: add r/m, r  (r,r/m = 0x03).
#define D_JIT_X86_OP_ADD_RM_R     0x01

// D_JIT_X86_OP_OR_RM_R
//   constant: or  r/m, r  (r,r/m = 0x0B).
#define D_JIT_X86_OP_OR_RM_R      0x09

// D_JIT_X86_OP_AND_RM_R
//   constant: and r/m, r  (r,r/m = 0x23).
#define D_JIT_X86_OP_AND_RM_R     0x21

// D_JIT_X86_OP_SUB_RM_R
//   constant: sub r/m, r  (r,r/m = 0x2B).
#define D_JIT_X86_OP_SUB_RM_R     0x29

// D_JIT_X86_OP_XOR_RM_R
//   constant: xor r/m, r  (the xor r,r zero-idiom).
#define D_JIT_X86_OP_XOR_RM_R     0x31

// D_JIT_X86_OP_CMP_RM_R
//   constant: cmp r/m, r  (r,r/m = 0x3B).
#define D_JIT_X86_OP_CMP_RM_R     0x39


//==============================================================================
// 8.  CONTROL TRANSFER + CONDITION CODES
//==============================================================================

// D_JIT_X86_OP_CALL_REL32
//   constant: call rel32 (disp32 from end of instruction).
#define D_JIT_X86_OP_CALL_REL32   0xE8

// D_JIT_X86_OP_JMP_REL32
//   constant: jmp  rel32.
#define D_JIT_X86_OP_JMP_REL32    0xE9

// D_JIT_X86_OP_JMP_REL8
//   constant: jmp  rel8  (short).
#define D_JIT_X86_OP_JMP_REL8     0xEB

// D_JIT_X86_OP_JCC_REL8
//   constant: jcc  rel8, +cc.
#define D_JIT_X86_OP_JCC_REL8     0x70

// D_JIT_X86_OP_GRP5
//   constant: group-5: indirect call/jmp/push.
#define D_JIT_X86_OP_GRP5         0xFF

// group-5 /digit selectors
// D_JIT_X86_GRP5_CALL_RM
//   constant: call r/m32.
#define D_JIT_X86_GRP5_CALL_RM    2
// D_JIT_X86_GRP5_JMP_RM
//   constant: jmp r/m32.
#define D_JIT_X86_GRP5_JMP_RM     4
// D_JIT_X86_GRP5_PUSH_RM
//   constant: push r/m32.
#define D_JIT_X86_GRP5_PUSH_RM    6

// 8.1    Condition codes (tttn) - add to 0x70 (Jcc rel8) or 0x0F80 (Jcc rel32)
//------------------------------------------------------------------------------
// D_JIT_X86_CC_O
//   constant: overflow.
#define D_JIT_X86_CC_O    0x0
// D_JIT_X86_CC_NO
//   constant: no overflow.
#define D_JIT_X86_CC_NO   0x1
// D_JIT_X86_CC_B
//   constant: below / carry.
#define D_JIT_X86_CC_B    0x2
// D_JIT_X86_CC_AE
//   constant: above-or-equal / no-carry.
#define D_JIT_X86_CC_AE   0x3
// D_JIT_X86_CC_E
//   constant: equal / zero.
#define D_JIT_X86_CC_E    0x4
// D_JIT_X86_CC_NE
//   constant: not-equal / not-zero.
#define D_JIT_X86_CC_NE   0x5
// D_JIT_X86_CC_BE
//   constant: below-or-equal.
#define D_JIT_X86_CC_BE   0x6
// D_JIT_X86_CC_A
//   constant: above.
#define D_JIT_X86_CC_A    0x7
// D_JIT_X86_CC_S
//   constant: sign.
#define D_JIT_X86_CC_S    0x8
// D_JIT_X86_CC_NS
//   constant: no sign.
#define D_JIT_X86_CC_NS   0x9
// D_JIT_X86_CC_P
//   constant: parity-even.
#define D_JIT_X86_CC_P    0xA
// D_JIT_X86_CC_NP
//   constant: parity-odd.
#define D_JIT_X86_CC_NP   0xB
// D_JIT_X86_CC_L
//   constant: less (signed).
#define D_JIT_X86_CC_L    0xC
// D_JIT_X86_CC_GE
//   constant: greater-or-equal (signed).
#define D_JIT_X86_CC_GE   0xD
// D_JIT_X86_CC_LE
//   constant: less-or-equal (signed).
#define D_JIT_X86_CC_LE   0xE
// D_JIT_X86_CC_G
//   constant: greater (signed).
#define D_JIT_X86_CC_G    0xF

// D_JIT_X86_JCC_REL8
//   macro: the one-byte opcode for `jcc rel8` with condition code cc.
#ifndef D_JIT_X86_JCC_REL8
    #define D_JIT_X86_JCC_REL8(cc)  (D_JIT_X86_OP_JCC_REL8 | ((cc) & 0xF))
#endif  // D_JIT_X86_JCC_REL8

// D_JIT_X86_JCC_REL32_OP2
//   macro: the SECOND opcode byte for `jcc rel32` (follows 0x0F) with cc.
#ifndef D_JIT_X86_JCC_REL32_OP2
    #define D_JIT_X86_JCC_REL32_OP2(cc)                                      \
        (D_JIT_X86_OP2_JCC_REL32 | ((cc) & 0xF))
#endif  // D_JIT_X86_JCC_REL32_OP2


//==============================================================================
// 9.  COMPLETE BYTE SEQUENCES
//==============================================================================
//   32-bit fixed fragments. The prologue/epilogue use EBP; the first cdecl
// integer argument sits at [EBP+8] once the frame is set up.

// D_JIT_X86_SEQ_PROLOGUE
//   constant: push ebp ; mov ebp, esp   (frame setup).
#define D_JIT_X86_SEQ_PROLOGUE        0x55, 0x89, 0xE5

// D_JIT_X86_SEQ_EPILOGUE
//   constant: pop ebp ; ret             (frame teardown).
#define D_JIT_X86_SEQ_EPILOGUE        0x5D, 0xC3

// D_JIT_X86_SEQ_EPILOGUE_LEAVE
//   constant: leave ; ret.
#define D_JIT_X86_SEQ_EPILOGUE_LEAVE  0xC9, 0xC3

// D_JIT_X86_SEQ_RET
//   constant: ret.
#define D_JIT_X86_SEQ_RET             0xC3

// D_JIT_X86_SEQ_TRAP
//   constant: int3 (breakpoint / trap padding).
#define D_JIT_X86_SEQ_TRAP            0xCC

// D_JIT_X86_SEQ_NOP1
//   constant: the 1-byte NOP, nop itself, one instruction of alignment padding;
// the same byte as D_JIT_X64_SEQ_NOP1.
#define D_JIT_X86_SEQ_NOP1  0x90

// D_JIT_X86_SEQ_NOP2
//   constant: the canonical 2-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP2.
#define D_JIT_X86_SEQ_NOP2  0x66, 0x90

// D_JIT_X86_SEQ_NOP3
//   constant: the canonical 3-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP3.
#define D_JIT_X86_SEQ_NOP3  0x0F, 0x1F, 0x00

// D_JIT_X86_SEQ_NOP4
//   constant: the canonical 4-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP4.
#define D_JIT_X86_SEQ_NOP4  0x0F, 0x1F, 0x40, 0x00

// D_JIT_X86_SEQ_NOP5
//   constant: the canonical 5-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP5.
#define D_JIT_X86_SEQ_NOP5  0x0F, 0x1F, 0x44, 0x00, 0x00

// D_JIT_X86_SEQ_NOP6
//   constant: the canonical 6-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP6.
#define D_JIT_X86_SEQ_NOP6  0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00

// D_JIT_X86_SEQ_NOP7
//   constant: the canonical 7-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP7.
#define D_JIT_X86_SEQ_NOP7  0x0F, 0x1F, 0x80, 0x00, 0x00, 0x00, 0x00

// D_JIT_X86_SEQ_NOP8
//   constant: the canonical 8-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP8.
#define D_JIT_X86_SEQ_NOP8  0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00

// D_JIT_X86_SEQ_NOP9
//   constant: the canonical 9-byte NOP, one instruction of alignment padding,
// its bytes separated by commas; the same bytes as D_JIT_X64_SEQ_NOP9.
#define D_JIT_X86_SEQ_NOP9                                                   \
    0x66, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00


//==============================================================================
// 10.  OPERAND MODEL
//==============================================================================
//   A register-or-memory operand, so one emitter can serve every addressing
// form. A memory operand encodes [base + index*scale + disp]; any part may be
// absent (base or index = -1, disp = 0). The general ModR/M+SIB+displacement
// encoding is handled internally by the emitters below. Immediates are passed
// as separate function arguments, not operands.

// dj_jit_x86_operand_kind
//   type: whether an operand names a register or a memory location.
typedef enum dj_jit_x86_operand_kind
{
    D_JIT_X86_KIND_REG = 0,
    D_JIT_X86_KIND_MEM = 1
} dj_jit_x86_operand_kind;

// dj_jit_x86_operand
//   type: a register or a memory reference.
//   fields:
//     kind  - REG or MEM.
//     base  - REG: the register; MEM: base register, or -1 for none.
//     index - MEM: index register, or -1 for none (unused for REG).
//     scale - MEM: index scale 1, 2, 4, or 8 (unused for REG).
//     disp  - MEM: signed displacement (unused for REG).
typedef struct dj_jit_x86_operand
{
    dj_jit_x86_operand_kind kind;
    int                    base;
    int                    index;
    int                    scale;
    int32_t                disp;
} dj_jit_x86_operand;

// 10.1   Operand constructors
//------------------------------------------------------------------------------
/**
 * @brief Makes a register operand.
 *
 * @param[in] _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return the operand.
 */
D_INLINE
dj_jit_x86_operand
d_jit_x86_reg(
    int _reg
)
{
    dj_jit_x86_operand o = { D_JIT_X86_KIND_REG, -1, -1, 1, 0 };

    o.base = _reg;

    return o;
}

/**
 * @brief Makes a memory operand, [_base + _disp].
 *
 * @param[in] _base  the base register, 0 to 7.
 * @param[in] _disp  the displacement.
 * @return the operand.
 */
D_INLINE
dj_jit_x86_operand
d_jit_x86_mem(
    int     _base,
    int32_t _disp
)
{
    dj_jit_x86_operand o = { D_JIT_X86_KIND_MEM, -1, -1, 1, 0 };

    o.base = _base;
    o.disp = _disp;

    return o;
}

/**
 * @brief Makes a memory operand, [_base + _index*_scale + _disp].
 *
 * @note ESP cannot be an index.
 *
 * @param[in] _base   the base register, 0 to 7, or -1 for none.
 * @param[in] _index  the index register, 0 to 7 but 4 (ESP).
 * @param[in] _scale  the index's scale: 1, 2, 4 or 8.
 * @param[in] _disp   the displacement.
 * @return the operand.
 */
D_INLINE
dj_jit_x86_operand
d_jit_x86_mem_index(
    int     _base,
    int     _index,
    int     _scale,
    int32_t _disp
)
{
    dj_jit_x86_operand o = { D_JIT_X86_KIND_MEM, -1, -1, 1, 0 };

    o.base  = _base;
    o.index = _index;
    o.scale = _scale;
    o.disp  = _disp;

    return o;
}

/**
 * @brief Makes an absolute memory operand, [_disp].
 *
 * @param[in] _disp  the address.
 * @return the operand.
 */
D_INLINE
dj_jit_x86_operand
d_jit_x86_mem_abs(
    int32_t _disp
)
{
    dj_jit_x86_operand o = { D_JIT_X86_KIND_MEM, -1, -1, 1, 0 };

    o.disp = _disp;

    return o;
}

// 10.2   Operation selectors
//------------------------------------------------------------------------------
// dj_jit_x86_alu
//   type: the eight group-1 ALU operations; the value is both the /digit for
// the immediate forms and the index of the register-form opcode.
typedef enum dj_jit_x86_alu
{
    D_JIT_X86_ALU_ADD = 0, D_JIT_X86_ALU_OR  = 1,
    D_JIT_X86_ALU_ADC = 2, D_JIT_X86_ALU_SBB = 3,
    D_JIT_X86_ALU_AND = 4, D_JIT_X86_ALU_SUB = 5,
    D_JIT_X86_ALU_XOR = 6, D_JIT_X86_ALU_CMP = 7
} dj_jit_x86_alu;

// dj_jit_x86_shift
//   type: shift/rotate operations (the /digit for the shift-group opcodes).
// SAL is an alias of SHL.
typedef enum dj_jit_x86_shift
{
    D_JIT_X86_SHIFT_ROL = 0, D_JIT_X86_SHIFT_ROR = 1,
    D_JIT_X86_SHIFT_RCL = 2, D_JIT_X86_SHIFT_RCR = 3,
    D_JIT_X86_SHIFT_SHL = 4, D_JIT_X86_SHIFT_SHR = 5,
    D_JIT_X86_SHIFT_SAR = 7, D_JIT_X86_SHIFT_SAL = 4
} dj_jit_x86_shift;

// dj_jit_x86_unary
//   type: the F7-group unary operations (the /digit for opcode 0xF7).
typedef enum dj_jit_x86_unary
{
    D_JIT_X86_UNARY_NOT  = 2, D_JIT_X86_UNARY_NEG  = 3,
    D_JIT_X86_UNARY_MUL  = 4, D_JIT_X86_UNARY_IMUL = 5,
    D_JIT_X86_UNARY_DIV  = 6, D_JIT_X86_UNARY_IDIV = 7
} dj_jit_x86_unary;


//==============================================================================
// 11.  INSTRUCTION EMITTERS
//==============================================================================
//   A reasonably complete integer encoder. Every operand-taking emitter routes
// through the internal ModR/M+SIB+displacement encoder, so registers and all
// memory addressing forms work uniformly. Branch emitters take a dj_jit_label
// (see jit.h) and patch their displacement on bind. Floating point and SSE are
// out of scope. Each returns 0 on success, -1 on an emit/encoding error.
//
//   cdecl reminder: integer arguments are on the stack (first at [ebp+8] once
// the frame is set up), the result is returned in EAX, and EAX/ECX/EDX are
// caller-saved.

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN

// 11.1   Data movement
//------------------------------------------------------------------------------
/**
 * @brief Emits mov _dst, _src for reg<-reg, reg<-mem, or mem<-reg (0x89 / 0x8B
 *        /r).
 *
 * @note A mem<-mem pair is rejected.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _dst  the destination operand: a register (d_jit_x86_reg) or
 *                      memory (d_jit_x86_mem and the like).
 * @param[in]     _src  the source operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_mov(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _dst,
    dj_jit_x86_operand _src
);

/**
 * @brief Emits mov _dst, imm32 into a register or memory (0xC7 /0 id).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _dst  the destination operand: a register (d_jit_x86_reg) or
 *                      memory (d_jit_x86_mem and the like).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_mov_imm32(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _dst,
    uint32_t           _imm
);

/**
 * @brief Emits lea _reg, _mem (0x8D /r).
 *
 * @note _mem must be a memory operand.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _mem  the memory operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_lea(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _mem
);

/**
 * @brief Emits movzx _reg, r/m8 (0F B6 /r) - zero-extend a byte.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_movzx8(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits movzx _reg, r/m16 (0F B7 /r) - zero-extend a word.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_movzx16(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits movsx _reg, r/m8 (0F BE /r) - sign-extend a byte.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_movsx8(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits movsx _reg, r/m16 (0F BF /r) - sign-extend a word.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_movsx16(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits xchg _rm, _reg (0x87 /r).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_xchg(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm,
    int                _reg
);

// 11.2   Arithmetic / logic
//------------------------------------------------------------------------------
/**
 * @brief Emits <op> _dst, _src for reg<-reg, reg<-mem, or mem<-reg.
 *
 * @note <op> is one of the eight ALU operations (register-form opcodes).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _op   the operation, a dj_jit_x86_alu value.
 * @param[in]     _dst  the destination operand: a register (d_jit_x86_reg) or
 *                      memory (d_jit_x86_mem and the like).
 * @param[in]     _src  the source operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_alu(
    dj_jit_buffer*     _buf,
    dj_jit_x86_alu     _op,
    dj_jit_x86_operand _dst,
    dj_jit_x86_operand _src
);

/**
 * @brief Emits <op> _dst, imm32 (0x81 /digit id).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _op   the operation, a dj_jit_x86_alu value.
 * @param[in]     _dst  the destination operand: a register (d_jit_x86_reg) or
 *                      memory (d_jit_x86_mem and the like).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_alu_imm32(
    dj_jit_buffer*     _buf,
    dj_jit_x86_alu     _op,
    dj_jit_x86_operand _dst,
    int32_t            _imm
);

/**
 * @brief Emits <op> _dst, imm8, sign-extended (0x83 /digit ib).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _op   the operation, a dj_jit_x86_alu value.
 * @param[in]     _dst  the destination operand: a register (d_jit_x86_reg) or
 *                      memory (d_jit_x86_mem and the like).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_alu_imm8(
    dj_jit_buffer*     _buf,
    dj_jit_x86_alu     _op,
    dj_jit_x86_operand _dst,
    int8_t             _imm
);

/**
 * @brief Emits test _rm, _reg (0x85 /r).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_test(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm,
    int                _reg
);

/**
 * @brief Emits test _rm, imm32 (0xF7 /0 id).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_test_imm32(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm,
    uint32_t           _imm
);

/**
 * @brief Emits not/neg/mul/imul/div/idiv _rm (0xF7 /digit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _op   the operation, a dj_jit_x86_unary value.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_unary(
    dj_jit_buffer*     _buf,
    dj_jit_x86_unary   _op,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits inc _rm (0xFF /0).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_inc(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits dec _rm (0xFF /1).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_dec(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits imul _reg, _rm - two-operand signed multiply (0F AF /r).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_imul(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits a shift or rotate of _rm by an immediate count (0xC1 /digit ib).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _op     the operation, a dj_jit_x86_shift value.
 * @param[in]     _rm     the r/m operand: a register (d_jit_x86_reg) or memory
 *                        (d_jit_x86_mem and the like).
 * @param[in]     _count  the shift count.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_shift(
    dj_jit_buffer*     _buf,
    dj_jit_x86_shift   _op,
    dj_jit_x86_operand _rm,
    uint8_t            _count
);

/**
 * @brief Emits a shift or rotate of _rm by CL (0xD3 /digit).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _op   the operation, a dj_jit_x86_shift value.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_shift_cl(
    dj_jit_buffer*     _buf,
    dj_jit_x86_shift   _op,
    dj_jit_x86_operand _rm
);

// 11.3   Stack
//------------------------------------------------------------------------------
/**
 * @brief Emits push r32 (0x50+rd).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_push_reg(
    dj_jit_buffer* _buf,
    int            _reg
);

/**
 * @brief Emits pop r32 (0x58+rd).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_pop_reg(
    dj_jit_buffer* _buf,
    int            _reg
);

/**
 * @brief Emits push r/m32 (0xFF /6) - register or memory.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_push(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits pop r/m32 (0x8F /0) - register or memory.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_pop(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits push imm32 (0x68 id).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_push_imm32(
    dj_jit_buffer* _buf,
    int32_t        _imm
);

// 11.4   Control flow (branch targets are dj_jit_label; see jit.h)
//------------------------------------------------------------------------------
/**
 * @brief Emits jmp _target, rel32 (0xE9 id), patched on bind.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_x86_emit_jmp(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jcc _target, rel32 (0F 80+cc id).
 *
 * @note _cc is a D_JIT_X86_CC_* value.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in]     _cc      the condition, a D_JIT_X86_CC_* value.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_x86_emit_jcc(
    dj_jit_buffer* _buf,
    int            _cc,
    dj_jit_label*  _target
);

/**
 * @brief Emits call _target, rel32 (0xE8 id), patched on bind.
 *
 * @param[in,out] _buf     the buffer the instruction is appended to.
 * @param[in,out] _target  the label the branch goes to, bound already or bound
 *                         later by d_jit_label_bind.
 * @return 0 on success, or -1 when the branch cannot be encoded, appended or
 *         linked to its label.
 */
D_NODISCARD
int
d_jit_x86_emit_call(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
);

/**
 * @brief Emits jmp r/m32 - indirect (0xFF /4).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_jmp_rm(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits call r/m32 - indirect (0xFF /2).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _rm   the r/m operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_call_rm(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
);

/**
 * @brief Emits ret and pop _bytes of stack args (0xC2 iw).
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _bytes  the bytes of stack arguments to pop.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_ret_imm16(
    dj_jit_buffer* _buf,
    uint16_t       _bytes
);

/**
 * @brief Emits setcc _rm8 (0F 90+cc /0).
 *
 * @note _rm8 is a byte register or memory.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _cc   the condition, a D_JIT_X86_CC_* value.
 * @param[in]     _rm8  the byte operand: a register (d_jit_x86_reg) or memory
 *                      (d_jit_x86_mem and the like).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_setcc(
    dj_jit_buffer*     _buf,
    int                _cc,
    dj_jit_x86_operand _rm8
);

/**
 * @brief Emits cdq - sign-extend EAX into EDX:EAX (0x99), for idiv.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_cdq(
    dj_jit_buffer* _buf
);

// 11.5   Frame + convenience helpers
//------------------------------------------------------------------------------
/**
 * @brief Emits push ebp ; mov ebp, esp  (D_JIT_X86_SEQ_PROLOGUE).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_prologue(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits pop ebp ; ret  (D_JIT_X86_SEQ_EPILOGUE).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_epilogue(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits ret (near return).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_ret(
    dj_jit_buffer* _buf
);

/**
 * @brief Emits exactly _n bytes of canonical multi-byte NOP padding.
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _n    the bytes of padding.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_nop(
    dj_jit_buffer* _buf,
    size_t         _n
);

/**
 * @brief Emits mov r32, imm32 in the compact form (0xB8+rd id).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_mov_reg_imm32(
    dj_jit_buffer* _buf,
    int            _reg,
    uint32_t       _imm
);

/**
 * @brief Emits mov _dst, _src, register to register (0x89 /r).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _dst  the destination register, 0 to 7 (a D_JIT_X86_REG_*
 *                      value).
 * @param[in]     _src  the source register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_mov_reg_reg(
    dj_jit_buffer* _buf,
    int            _dst,
    int            _src
);

/**
 * @brief Emits add r32, imm32 (0x81 /0 id).
 *
 * @param[in,out] _buf  the buffer the instruction is appended to.
 * @param[in]     _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_add_reg_imm32(
    dj_jit_buffer* _buf,
    int            _reg,
    int32_t        _imm
);

/**
 * @brief Emits mov _reg, [ebp + 8 + 4*_index] - load the _index-th cdecl
 *        integer argument (0-based), given a standard EBP frame.
 *
 * @param[in,out] _buf    the buffer the instruction is appended to.
 * @param[in]     _reg    the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @param[in]     _index  the argument's index, from 0.
 * @return 0 on success, or -1 when the instruction cannot be encoded or
 *         appended.
 */
D_NODISCARD
int
d_jit_x86_emit_load_arg(
    dj_jit_buffer* _buf,
    int            _reg,
    int            _index
);

/**
 * @brief Names register _reg.
 *
 * @param[in] _reg  the register, 0 to 7 (a D_JIT_X86_REG_* value).
 * @return the lowercase 32-bit name ("eax".."edi"), else "?".
 */
const char*
d_jit_x86_reg_name(
    int _reg
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_JIT_X86_H
