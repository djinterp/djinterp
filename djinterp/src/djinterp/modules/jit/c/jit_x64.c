/*******************************************************************************
* djinterp [jit]                                                       jit_x64.c
*
* djinterp x86-64 JIT encoder - implementation (jit_x64.h).
*   The instruction emitters: each encodes one x86-64 instruction from the
* module's byte constants and appends it to a dj_jit_buffer. REX.B for extended
* registers is applied where needed.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_x64.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_x64.h"  // corresponding header


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Says whether a register needs REX.B: whether it is r8 to r15.
 *
 * @param[in] _reg  the register, 0 to 15.
 * @return 1 when it does, 0 when it does not.
 */
static
int
d_jit_x64_internal_needs_rexb(
    int _reg
)
{
    return (_reg & 0x8) ? 1 : 0;
}


//==============================================================================
// 2.  EMITTERS
//==============================================================================

/*
d_jit_x64_emit_prologue
  The bytes of D_JIT_X64_SEQ_PROLOGUE.
*/
int
d_jit_x64_emit_prologue(
    dj_jit_buffer* _buf
)
{
    static const unsigned char seq[] = { D_JIT_X64_SEQ_PROLOGUE };

    return d_jit_emit(_buf,
                      seq,
                      sizeof seq);
}

/*
d_jit_x64_emit_epilogue
  The bytes of D_JIT_X64_SEQ_EPILOGUE.
*/
int
d_jit_x64_emit_epilogue(
    dj_jit_buffer* _buf
)
{
    static const unsigned char seq[] = { D_JIT_X64_SEQ_EPILOGUE };

    return d_jit_emit(_buf,
                      seq,
                      sizeof seq);
}

/*
d_jit_x64_emit_ret
  The byte D_JIT_X64_OP_RET.
*/
int
d_jit_x64_emit_ret(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u8(_buf,
                         D_JIT_X64_OP_RET);
}

/*
d_jit_x64_emit_nop
  Nine-byte NOPs while more than nine bytes are left, then the one canonical NOP
of the length that remains.
*/
int
d_jit_x64_emit_nop(
    dj_jit_buffer* _buf,
    size_t         _n
)
{
    // the canonical 1..9-byte NOP encodings, indexed by length
    static const unsigned char n1[] = { D_JIT_X64_SEQ_NOP1 };
    static const unsigned char n2[] = { D_JIT_X64_SEQ_NOP2 };
    static const unsigned char n3[] = { D_JIT_X64_SEQ_NOP3 };
    static const unsigned char n4[] = { D_JIT_X64_SEQ_NOP4 };
    static const unsigned char n5[] = { D_JIT_X64_SEQ_NOP5 };
    static const unsigned char n6[] = { D_JIT_X64_SEQ_NOP6 };
    static const unsigned char n7[] = { D_JIT_X64_SEQ_NOP7 };
    static const unsigned char n8[] = { D_JIT_X64_SEQ_NOP8 };
    static const unsigned char n9[] = { D_JIT_X64_SEQ_NOP9 };
    static const unsigned char* const table[10] = {
        NULL, n1, n2, n3, n4, n5, n6, n7, n8, n9
    };
    while (_n > 0)
    {
        size_t chunk = (_n > 9) ? 9 : _n;
        if (d_jit_emit(_buf,
                       table[chunk],
                       chunk) != 0)
        {
            return -1;
        }

        _n -= chunk;
    }

    return 0;
}

/*
d_jit_x64_emit_mov_reg_imm32
  B8+rd with the immediate, after a REX.B prefix for r8 to r15; the 32-bit write
clears the register's high half.
*/
int
d_jit_x64_emit_mov_reg_imm32(
    dj_jit_buffer* _buf,
    int            _reg,
    uint32_t       _imm
)
{
    // [REX.B] B8+rd id  - writing r32 zero-extends into r64
    if (d_jit_x64_internal_needs_rexb(_reg))
    {
        if (d_jit_emit_u8(_buf,
                          D_JIT_X64_REX_B_BYTE) != 0)
        {
            return -1;
        }
    }

    uint8_t op = (uint8_t)(D_JIT_X64_OP_MOV_R_IMM32 + (_reg & 7));
    if (d_jit_emit_u8(_buf,
                      op) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          _imm);
}

/*
d_jit_x64_emit_mov_reg_reg
  REX.W, with R and B for the registers past 7, then 0x89 /r with the source in
reg and the destination in r/m.
*/
int
d_jit_x64_emit_mov_reg_reg(
    dj_jit_buffer* _buf,
    int            _dst,
    int            _src
)
{
    // REX.W [+R/+B] 89 /r  (r/m <- r, so rm=_dst, reg=_src)
    uint8_t rex = (uint8_t)D_JIT_X64_REX(1,
                                         d_jit_x64_internal_needs_rexb(_src),
                                         0,
                                         d_jit_x64_internal_needs_rexb(_dst));
    uint8_t modrm = (uint8_t)D_JIT_X64_MODRM(D_JIT_X64_MOD_REG,
                                             _src,
                                             _dst);
    if (d_jit_emit_u8(_buf,
                      rex) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X64_OP_MOV_RM_R) != 0)
    {
        return -1;
    }

    return d_jit_emit_u8(_buf,
                         modrm);
}

/*
d_jit_x64_emit_add_reg_imm32
  REX.W, with B for a register past 7, then 0x81 /0 and the immediate.
*/
int
d_jit_x64_emit_add_reg_imm32(
    dj_jit_buffer* _buf,
    int            _reg,
    int32_t        _imm
)
{
    // REX.W [+B] 81 /0 id
    uint8_t rex = (uint8_t)D_JIT_X64_REX(1,
                                         0,
                                         0,
                                         d_jit_x64_internal_needs_rexb(_reg));
    uint8_t modrm = (uint8_t)D_JIT_X64_MODRM(D_JIT_X64_MOD_REG,
                                             D_JIT_X64_GRP1_ADD,
                                             _reg);
    if (d_jit_emit_u8(_buf,
                      rex) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X64_OP_GRP1_RM_IMM32) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      modrm) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          (uint32_t)_imm);
}

/*
d_jit_x64_emit_call_reg
  0xFF /2, after a REX.B prefix for r8 to r15.
*/
int
d_jit_x64_emit_call_reg(
    dj_jit_buffer* _buf,
    int            _reg
)
{
    // [REX.B] FF /2
    uint8_t modrm = (uint8_t)D_JIT_X64_MODRM(D_JIT_X64_MOD_REG,
                                             D_JIT_X64_GRP5_CALL_RM,
                                             _reg);
    if (d_jit_x64_internal_needs_rexb(_reg))
    {
        if (d_jit_emit_u8(_buf,
                          D_JIT_X64_REX_B_BYTE) != 0)
        {
            return -1;
        }
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X64_OP_GRP5) != 0)
    {
        return -1;
    }

    return d_jit_emit_u8(_buf,
                         modrm);
}

/*
d_jit_x64_reg_name
  The name from a table of the sixteen 64-bit registers, indexed by the number;
"?" outside it.
*/
const char*
d_jit_x64_reg_name(
    int _reg
)
{
    static const char* const names[16] = {
        "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi",
        "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"
    };

    return ( (_reg >= 0) &&
             (_reg < 16) ) ? names[_reg] : "?";
}
