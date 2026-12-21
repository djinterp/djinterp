/*******************************************************************************
* djinterp [jit]                                                       jit_x86.c
*
* djinterp x86 (32-bit) JIT encoder - implementation (jit_x86.h).
*   A general ModR/M + SIB + displacement encoder drives every operand-taking
* instruction, so register-direct and all memory addressing forms
* ([base + index*scale + disp], absolute, index-only) share one code path.
* Branch emitters record their rel32 with the shared label facility in jit.h.
* Encodings were cross-checked against `as --32` / objdump.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_x86.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_x86.h"  // corresponding header


//==============================================================================
// 1.  INTERNAL ENCODING HELPERS
//==============================================================================

/**
 * @brief Says whether a value fits 8 signed bits.
 *
 * @param[in] _v  the value.
 * @return 1 when it fits, 0 when it does not.
 */
static
int
d_jit_x86_fits_int8(
    int32_t _v
)
{
    return ( (_v >= -128) &&
             (_v <= 127) );
}

/**
 * @brief The SIB scale field of an index's scale.
 *
 * @param[in]  _scale  the scale: 1, 2, 4 or 8.
 * @param[out] _field  receives the field.
 * @return 0 on success, or -1 when the scale is none of those.
 */
static
int
d_jit_x86_scale_field(
    int  _scale,
    int* _field
)
{
    switch (_scale)
    {
        case 1: *_field = D_JIT_X86_SIB_SCALE_1; break;
        case 2: *_field = D_JIT_X86_SIB_SCALE_2; break;
        case 4: *_field = D_JIT_X86_SIB_SCALE_4; break;
        case 8: *_field = D_JIT_X86_SIB_SCALE_8; break;
        default: return -1;
    }

    return 0;
}

/**
 * @brief The ModR/M mod of a memory operand with a base register.
 *
 * @param[in] _base  the base register.
 * @param[in] _disp  the displacement.
 * @return D_JIT_X86_MOD_INDIRECT for no displacement, D_JIT_X86_MOD_DISP8
 *         for one that fits a byte, D_JIT_X86_MOD_DISP32 for any other.
 *
 * EBP as a base always takes a displacement: mod 00 with its number means
 * an absolute disp32, or no base under a SIB.
 */
static
int
d_jit_x86_disp_mod(
    int     _base,
    int32_t _disp
)
{
    if ( (_disp == 0) &&
         (_base != D_JIT_X86_REG_EBP) )
    {
        return D_JIT_X86_MOD_INDIRECT;
    }

    if (d_jit_x86_fits_int8(_disp))
    {
        return D_JIT_X86_MOD_DISP8;
    }

    return D_JIT_X86_MOD_DISP32;
}

/**
 * @brief Emits the displacement a mod calls for.
 *
 * @param[in,out] _buf   the buffer.
 * @param[in]     _mod   the mod the ModR/M byte was given.
 * @param[in]     _disp  the displacement.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_x86_emit_disp(
    dj_jit_buffer* _buf,
    int            _mod,
    int32_t        _disp
)
{
    if (_mod == D_JIT_X86_MOD_DISP8)
    {
        return d_jit_emit_u8(_buf,
                             (uint8_t)(_disp & 0xFF));
    }

    if (_mod == D_JIT_X86_MOD_DISP32)
    {
        return d_jit_emit_u32(_buf,
                              (uint32_t)_disp);
    }

    return 0;
}

/**
 * @brief Emits a memory operand's ModR/M byte for a SIB form, the SIB byte
 *        and the displacement.
 *
 * @param[in,out] _buf          the buffer.
 * @param[in]     _rf           the reg field, 0 to 7.
 * @param[in]     _base         the base register, or -1 for none.
 * @param[in]     _scale_field  the SIB scale field.
 * @param[in]     _idx_field    the SIB index field.
 * @param[in]     _disp         the displacement.
 * @return 0 on success, or -1 when a byte cannot be appended.
 *
 * With no base, mod 00 and SIB base 101 mean [index*scale + disp32]; with
 * one, the mod is the displacement's, as without a SIB.
 */
static
int
d_jit_x86_emit_sib_form(
    dj_jit_buffer* _buf,
    int            _rf,
    int            _base,
    int            _scale_field,
    int            _idx_field,
    int32_t        _disp
)
{
    int sib_base  = D_JIT_X86_SIB_BASE_NONE;
    int mod       = D_JIT_X86_MOD_INDIRECT;
    int disp_kind = D_JIT_X86_MOD_DISP32;

    if (_base >= 0)
    {
        sib_base  = _base;
        mod       = d_jit_x86_disp_mod(_base,
                                       _disp);
        disp_kind = mod;
    }

    if (d_jit_emit_u8(_buf,
                      (uint8_t)D_JIT_X86_MODRM(mod,
                                               _rf,
                                               D_JIT_X86_RM_SIB)) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      (uint8_t)D_JIT_X86_SIB(_scale_field,
                                             _idx_field,
                                             sib_base)) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_disp(_buf,
                               disp_kind,
                               _disp);
}

/**
 * @brief Emits the ModR/M byte, with the SIB byte and displacement the operand
 *        needs.
 *
 * @param[in,out] _buf        the buffer.
 * @param[in]     _reg_field  the reg field: a register, or an opcode extension
 *                            digit.
 * @param[in]     _rm         the r/m operand.
 * @return 0 on success, or -1 when the scale is not 1, 2, 4 or 8, ESP is the
 *         index, or a byte cannot be appended.
 *
 * The core of the encoder; every form was checked against the assembler. A
 * register is mod 3; no base and no index is an absolute disp32; a base without
 * an index takes no SIB unless it is ESP, and EBP always takes a displacement;
 * any index takes a SIB.
 */
static
int
d_jit_x86_emit_rm(
    dj_jit_buffer*            _buf,
    int                       _reg_field,
    const dj_jit_x86_operand* _rm
)
{
    int rf          = _reg_field & 7;
    int base        = _rm->base;
    int index       = _rm->index;
    int scale_field = D_JIT_X86_SIB_SCALE_1;
    int idx_field   = 0;
    int mod         = 0;

    if (_rm->kind == D_JIT_X86_KIND_REG)
    {
        return d_jit_emit_u8(_buf,
                             (uint8_t)D_JIT_X86_MODRM(D_JIT_X86_MOD_REG,
                                                      rf,
                                                      base));
    }

    // an index needs a scale the SIB byte can say, and ESP cannot index
    if (index >= 0)
    {
        if (d_jit_x86_scale_field(_rm->scale,
                                  &scale_field) != 0)
        {
            return -1;
        }

        if (index == D_JIT_X86_REG_ESP)
        {
            return -1;
        }
    }

    // no base and no index: absolute [disp32] via rm=101, mod=00
    if ( (base < 0) &&
         (index < 0) )
    {
        if (d_jit_emit_u8(_buf,
                          (uint8_t)D_JIT_X86_MODRM(D_JIT_X86_MOD_INDIRECT,
                                                   rf,
                                                   D_JIT_X86_RM_DISP32)) != 0)
        {
            return -1;
        }

        return d_jit_emit_u32(_buf,
                              (uint32_t)_rm->disp);
    }

    // simple [base + disp] with no index and base != ESP: no SIB byte
    if ( (index < 0) &&
         (base != D_JIT_X86_REG_ESP) )
    {
        mod = d_jit_x86_disp_mod(base,
                                 _rm->disp);

        if (d_jit_emit_u8(_buf,
                          (uint8_t)D_JIT_X86_MODRM(mod,
                                                   rf,
                                                   base)) != 0)
        {
            return -1;
        }

        return d_jit_x86_emit_disp(_buf,
                                   mod,
                                   _rm->disp);
    }

    // a SIB byte is required (there is an index, or the base is ESP)
    idx_field = (index < 0) ? D_JIT_X86_SIB_INDEX_NONE : (index & 7);

    return d_jit_x86_emit_sib_form(_buf,
                                   rf,
                                   base,
                                   scale_field,
                                   idx_field,
                                   _rm->disp);
}

/**
 * @brief Emits a two-byte-opcode instruction: 0x0F, the second byte, then the
 *        ModR/M encoding.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op2  the second opcode byte.
 * @param[in]     _reg  the reg field.
 * @param[in]     _rm   the r/m operand.
 * @return 0 on success, or -1 when it cannot be encoded or appended.
 */
static
int
d_jit_x86_emit_0f(
    dj_jit_buffer*            _buf,
    uint8_t                   _op2,
    int                       _reg,
    const dj_jit_x86_operand* _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_TWOBYTE) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      _op2) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             _reg,
                             _rm);
}


//==============================================================================
// 2.  DATA MOVEMENT
//==============================================================================

/*
d_jit_x86_emit_mov
  0x89 /r when the source is a register, else 0x8B /r when the destination is;
two memory operands are refused.
*/
int
d_jit_x86_emit_mov(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _dst,
    dj_jit_x86_operand _src
)
{
    if (_src.kind == D_JIT_X86_KIND_REG)  // 0x89 /r: rm <- reg
    {
        if (d_jit_emit_u8(_buf,
                          D_JIT_X86_OP_MOV_RM_R) != 0)
        {
            return -1;
        }

        return d_jit_x86_emit_rm(_buf,
                                 _src.base,
                                 &_dst);
    }

    if (_dst.kind == D_JIT_X86_KIND_REG)  // 0x8B /r: reg <- rm
    {
        if (d_jit_emit_u8(_buf,
                          D_JIT_X86_OP_MOV_R_RM) != 0)
        {
            return -1;
        }

        return d_jit_x86_emit_rm(_buf,
                                 _dst.base,
                                 &_src);
    }

    return -1;                                       // mem <- mem: invalid
}

/*
d_jit_x86_emit_mov_imm32
  The byte D_JIT_X86_OP_MOV_RM_IMM32, then the r/m encoding of _dst with reg 0,
then the 32-bit _imm.
*/
int
d_jit_x86_emit_mov_imm32(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _dst,
    uint32_t           _imm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_MOV_RM_IMM32) != 0)
    {
        return -1;
    }

    if (d_jit_x86_emit_rm(_buf,
                          0,
                          &_dst) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          _imm);
}

/*
d_jit_x86_emit_lea
  The byte D_JIT_X86_OP_LEA, then the r/m encoding of _mem with reg _reg. -1
when _mem is not a memory operand.
*/
int
d_jit_x86_emit_lea(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _mem
)
{
    if (_mem.kind != D_JIT_X86_KIND_MEM)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_LEA) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             _reg,
                             &_mem);
}

/*
d_jit_x86_emit_movzx8
  The two-byte opcode 0x0F D_JIT_X86_OP2_MOVZX_B, then the r/m encoding.
*/
int
d_jit_x86_emit_movzx8(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
)
{
    return d_jit_x86_emit_0f(_buf,
                             D_JIT_X86_OP2_MOVZX_B,
                             _reg,
                             &_rm);
}

/*
d_jit_x86_emit_movzx16
  The two-byte opcode 0x0F D_JIT_X86_OP2_MOVZX_W, then the r/m encoding.
*/
int
d_jit_x86_emit_movzx16(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
)
{
    return d_jit_x86_emit_0f(_buf,
                             D_JIT_X86_OP2_MOVZX_W,
                             _reg,
                             &_rm);
}

/*
d_jit_x86_emit_movsx8
  The two-byte opcode 0x0F D_JIT_X86_OP2_MOVSX_B, then the r/m encoding.
*/
int
d_jit_x86_emit_movsx8(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
)
{
    return d_jit_x86_emit_0f(_buf,
                             D_JIT_X86_OP2_MOVSX_B,
                             _reg,
                             &_rm);
}

/*
d_jit_x86_emit_movsx16
  The two-byte opcode 0x0F D_JIT_X86_OP2_MOVSX_W, then the r/m encoding.
*/
int
d_jit_x86_emit_movsx16(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
)
{
    return d_jit_x86_emit_0f(_buf,
                             D_JIT_X86_OP2_MOVSX_W,
                             _reg,
                             &_rm);
}

/*
d_jit_x86_emit_xchg
  The byte D_JIT_X86_OP_XCHG_RM_R, then the r/m encoding of _rm with reg _reg.
*/
int
d_jit_x86_emit_xchg(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm,
    int                _reg
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_XCHG_RM_R) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             _reg,
                             &_rm);
}


//==============================================================================
// 3.  ARITHMETIC / LOGIC
//==============================================================================

//   The eight ALU operations occupy fixed opcode blocks: for operation N
// (ADD=0 .. CMP=7) the r/m<-r form is 0x01+8N and the r<-r/m form is 0x03+8N,
// while the immediate forms use group-1 opcodes with /digit = N.

/*
d_jit_x86_emit_alu
  The register-form opcode of the group, 8N+1 when the source is a register,
else 8N+3 when the destination is, then the r/m encoding; two memory operands,
or an operation outside the eight, are refused.
*/
int
d_jit_x86_emit_alu(
    dj_jit_buffer*     _buf,
    dj_jit_x86_alu     _op,
    dj_jit_x86_operand _dst,
    dj_jit_x86_operand _src
)
{
    if ( ((int)_op < 0) ||
         ((int)_op > 7) )
    {
        return -1;
    }

    if (_src.kind == D_JIT_X86_KIND_REG)  // rm <- reg: 0x01+8N
    {
        if (d_jit_emit_u8(_buf,
                          (uint8_t)((int)_op * 8 + 1)) != 0)
        {
            return -1;
        }

        return d_jit_x86_emit_rm(_buf,
                                 _src.base,
                                 &_dst);
    }

    if (_dst.kind == D_JIT_X86_KIND_REG)  // reg <- rm: 0x03+8N
    {
        if (d_jit_emit_u8(_buf,
                          (uint8_t)((int)_op * 8 + 3)) != 0)
        {
            return -1;
        }

        return d_jit_x86_emit_rm(_buf,
                                 _dst.base,
                                 &_src);
    }

    return -1;
}

/*
d_jit_x86_emit_alu_imm32
  The byte D_JIT_X86_OP_GRP1_RM_IMM32, then the r/m encoding of _dst with reg
_op, then the 32-bit _imm. -1 when _op is negative or _op exceeds 7.
*/
int
d_jit_x86_emit_alu_imm32(
    dj_jit_buffer*     _buf,
    dj_jit_x86_alu     _op,
    dj_jit_x86_operand _dst,
    int32_t            _imm
)
{
    if ( ((int)_op < 0) ||
         ((int)_op > 7) )
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP1_RM_IMM32) != 0)
    {
        return -1;
    }

    if (d_jit_x86_emit_rm(_buf,
                          (int)_op,
                          &_dst) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          (uint32_t)_imm);
}

/*
d_jit_x86_emit_alu_imm8
  The byte D_JIT_X86_OP_GRP1_RM_IMM8, then the r/m encoding of _dst with reg
_op, then the byte _imm. -1 when _op is negative or _op exceeds 7.
*/
int
d_jit_x86_emit_alu_imm8(
    dj_jit_buffer*     _buf,
    dj_jit_x86_alu     _op,
    dj_jit_x86_operand _dst,
    int8_t             _imm
)
{
    if ( ((int)_op < 0) ||
         ((int)_op > 7) )
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP1_RM_IMM8) != 0)
    {
        return -1;
    }

    if (d_jit_x86_emit_rm(_buf,
                          (int)_op,
                          &_dst) != 0)
    {
        return -1;
    }

    return d_jit_emit_u8(_buf,
                         (uint8_t)_imm);
}

/*
d_jit_x86_emit_test
  The byte D_JIT_X86_OP_TEST_RM_R, then the r/m encoding of _rm with reg _reg.
*/
int
d_jit_x86_emit_test(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm,
    int                _reg
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_TEST_RM_R) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             _reg,
                             &_rm);
}

/*
d_jit_x86_emit_test_imm32
  The byte D_JIT_X86_OP_GRP3, then the r/m encoding of _rm with reg 0, then the
32-bit _imm.
*/
int
d_jit_x86_emit_test_imm32(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm,
    uint32_t           _imm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP3) != 0)  // /0
    {
        return -1;
    }

    if (d_jit_x86_emit_rm(_buf,
                          0,
                          &_rm) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          _imm);
}

/*
d_jit_x86_emit_unary
  The byte D_JIT_X86_OP_GRP3, then the r/m encoding of _rm with reg _op.
*/
int
d_jit_x86_emit_unary(
    dj_jit_buffer*     _buf,
    dj_jit_x86_unary   _op,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP3) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             (int)_op,
                             &_rm);
}

/*
d_jit_x86_emit_inc
  The byte D_JIT_X86_OP_GRP5, then the r/m encoding of _rm with reg 0.
*/
int
d_jit_x86_emit_inc(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP5) != 0)  // /0
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             0,
                             &_rm);
}

/*
d_jit_x86_emit_dec
  The byte D_JIT_X86_OP_GRP5, then the r/m encoding of _rm with reg 1.
*/
int
d_jit_x86_emit_dec(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP5) != 0)  // /1
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             1,
                             &_rm);
}

/*
d_jit_x86_emit_imul
  The two-byte opcode 0x0F D_JIT_X86_OP2_IMUL_RM, then the r/m encoding.
*/
int
d_jit_x86_emit_imul(
    dj_jit_buffer*     _buf,
    int                _reg,
    dj_jit_x86_operand _rm
)
{
    return d_jit_x86_emit_0f(_buf,
                             D_JIT_X86_OP2_IMUL_RM,
                             _reg,
                             &_rm);
}

/*
d_jit_x86_emit_shift
  The byte D_JIT_X86_OP_GRP2_IMM8, then the r/m encoding of _rm with reg _op,
then the byte _count.
*/
int
d_jit_x86_emit_shift(
    dj_jit_buffer*     _buf,
    dj_jit_x86_shift   _op,
    dj_jit_x86_operand _rm,
    uint8_t            _count
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP2_IMM8) != 0)
    {
        return -1;
    }

    if (d_jit_x86_emit_rm(_buf,
                          (int)_op,
                          &_rm) != 0)
    {
        return -1;
    }

    return d_jit_emit_u8(_buf,
                         _count);
}

/*
d_jit_x86_emit_shift_cl
  The byte D_JIT_X86_OP_GRP2_CL, then the r/m encoding of _rm with reg _op.
*/
int
d_jit_x86_emit_shift_cl(
    dj_jit_buffer*     _buf,
    dj_jit_x86_shift   _op,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP2_CL) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             (int)_op,
                             &_rm);
}


//==============================================================================
// 4.  STACK
//==============================================================================

/*
d_jit_x86_emit_push_reg
  The byte (uint8_t)(D_JIT_X86_OP_PUSH_R + (_reg & 7)).
*/
int
d_jit_x86_emit_push_reg(
    dj_jit_buffer* _buf,
    int            _reg
)
{
    return d_jit_emit_u8(_buf,
                         (uint8_t)(D_JIT_X86_OP_PUSH_R + (_reg & 7)));
}

/*
d_jit_x86_emit_pop_reg
  The byte (uint8_t)(D_JIT_X86_OP_POP_R + (_reg & 7)).
*/
int
d_jit_x86_emit_pop_reg(
    dj_jit_buffer* _buf,
    int            _reg
)
{
    return d_jit_emit_u8(_buf,
                         (uint8_t)(D_JIT_X86_OP_POP_R + (_reg & 7)));
}

/*
d_jit_x86_emit_push
  The byte D_JIT_X86_OP_GRP5, then the r/m encoding of _rm with reg 6.
*/
int
d_jit_x86_emit_push(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP5) != 0)  // /6
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             6,
                             &_rm);
}

/*
d_jit_x86_emit_pop
  The byte D_JIT_X86_OP_POP_RM, then the r/m encoding of _rm with reg 0.
*/
int
d_jit_x86_emit_pop(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_POP_RM) != 0)  // /0
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             0,
                             &_rm);
}

/*
d_jit_x86_emit_push_imm32
  The byte D_JIT_X86_OP_PUSH_IMM32, then the 32-bit _imm.
*/
int
d_jit_x86_emit_push_imm32(
    dj_jit_buffer* _buf,
    int32_t        _imm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_PUSH_IMM32) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          (uint32_t)_imm);
}


//==============================================================================
// 5.  CONTROL FLOW
//==============================================================================

/**
 * @brief Patches a rel32 field so the branch reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the field's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the field is not in the buffer.
 *
 * X86 measures rel32 from the end of the field, its offset plus 4.
 */
static
int
d_jit_x86_reloc_rel32(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)(_at + 4);

    return d_jit_buffer_patch(_buf,
                              _at,
                              (uint32_t)disp,
                              4);
}

/*
d_jit_x86_emit_jmp
  0xE9 with a zero rel32, which the label patches.
*/
int
d_jit_x86_emit_jmp(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    size_t at = 0;
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_JMP_REL32) != 0)
    {
        return -1;
    }

    at = _buf->size;
    if (d_jit_emit_u32(_buf,
                       0) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _target,
                                 at,
                                 d_jit_x86_reloc_rel32);
}

/*
d_jit_x86_emit_jcc
  0x0F 0x80+cc with a zero rel32, which the label patches.
*/
int
d_jit_x86_emit_jcc(
    dj_jit_buffer* _buf,
    int            _cc,
    dj_jit_label*  _target
)
{
    size_t at = 0;
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_TWOBYTE) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_JCC_REL32_OP2(_cc)) != 0)
    {
        return -1;
    }

    at = _buf->size;
    if (d_jit_emit_u32(_buf,
                       0) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _target,
                                 at,
                                 d_jit_x86_reloc_rel32);
}

/*
d_jit_x86_emit_call
  0xE8 with a zero rel32, which the label patches.
*/
int
d_jit_x86_emit_call(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    size_t at = 0;
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_CALL_REL32) != 0)
    {
        return -1;
    }

    at = _buf->size;
    if (d_jit_emit_u32(_buf,
                       0) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _target,
                                 at,
                                 d_jit_x86_reloc_rel32);
}

/*
d_jit_x86_emit_jmp_rm
  The byte D_JIT_X86_OP_GRP5, then the r/m encoding of _rm with reg
D_JIT_X86_GRP5_JMP_RM.
*/
int
d_jit_x86_emit_jmp_rm(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP5) != 0)  // /4
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             D_JIT_X86_GRP5_JMP_RM,
                             &_rm);
}

/*
d_jit_x86_emit_call_rm
  The byte D_JIT_X86_OP_GRP5, then the r/m encoding of _rm with reg
D_JIT_X86_GRP5_CALL_RM.
*/
int
d_jit_x86_emit_call_rm(
    dj_jit_buffer*     _buf,
    dj_jit_x86_operand _rm
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_GRP5) != 0)  // /2
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             D_JIT_X86_GRP5_CALL_RM,
                             &_rm);
}

/*
d_jit_x86_emit_ret_imm16
  The byte D_JIT_X86_OP_RET_IMM16, then the 16-bit _bytes.
*/
int
d_jit_x86_emit_ret_imm16(
    dj_jit_buffer* _buf,
    uint16_t       _bytes
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_RET_IMM16) != 0)
    {
        return -1;
    }

    return d_jit_emit_u16(_buf,
                          _bytes);
}

/*
d_jit_x86_emit_setcc
  The byte D_JIT_X86_OP_TWOBYTE, then the byte (uint8_t)(D_JIT_X86_OP2_SETCC_RM
| (_cc & 0xF)), then the r/m encoding of _rm8 with reg 0.
*/
int
d_jit_x86_emit_setcc(
    dj_jit_buffer*     _buf,
    int                _cc,
    dj_jit_x86_operand _rm8
)
{
    if (d_jit_emit_u8(_buf,
                      D_JIT_X86_OP_TWOBYTE) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      (uint8_t)(D_JIT_X86_OP2_SETCC_RM | (_cc & 0xF))) != 0)
    {
        return -1;
    }

    return d_jit_x86_emit_rm(_buf,
                             0,
                             &_rm8);       // /0
}

/*
d_jit_x86_emit_cdq
  The byte D_JIT_X86_OP_CDQ.
*/
int
d_jit_x86_emit_cdq(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u8(_buf,
                         D_JIT_X86_OP_CDQ);
}


//==============================================================================
// 6.  FRAME + CONVENIENCE HELPERS
//==============================================================================

/*
d_jit_x86_emit_prologue
  The bytes of D_JIT_X86_SEQ_PROLOGUE.
*/
int
d_jit_x86_emit_prologue(
    dj_jit_buffer* _buf
)
{
    static const unsigned char seq[] = { D_JIT_X86_SEQ_PROLOGUE };

    return d_jit_emit(_buf,
                      seq,
                      sizeof seq);
}

/*
d_jit_x86_emit_epilogue
  The bytes of D_JIT_X86_SEQ_EPILOGUE.
*/
int
d_jit_x86_emit_epilogue(
    dj_jit_buffer* _buf
)
{
    static const unsigned char seq[] = { D_JIT_X86_SEQ_EPILOGUE };

    return d_jit_emit(_buf,
                      seq,
                      sizeof seq);
}

/*
d_jit_x86_emit_ret
  The byte D_JIT_X86_OP_RET.
*/
int
d_jit_x86_emit_ret(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u8(_buf,
                         D_JIT_X86_OP_RET);
}

/*
d_jit_x86_emit_nop
  Nine-byte NOPs while more than nine bytes are left, then the one canonical NOP
of the length that remains.
*/
int
d_jit_x86_emit_nop(
    dj_jit_buffer* _buf,
    size_t         _n
)
{
    static const unsigned char n1[] = { D_JIT_X86_SEQ_NOP1 };
    static const unsigned char n2[] = { D_JIT_X86_SEQ_NOP2 };
    static const unsigned char n3[] = { D_JIT_X86_SEQ_NOP3 };
    static const unsigned char n4[] = { D_JIT_X86_SEQ_NOP4 };
    static const unsigned char n5[] = { D_JIT_X86_SEQ_NOP5 };
    static const unsigned char n6[] = { D_JIT_X86_SEQ_NOP6 };
    static const unsigned char n7[] = { D_JIT_X86_SEQ_NOP7 };
    static const unsigned char n8[] = { D_JIT_X86_SEQ_NOP8 };
    static const unsigned char n9[] = { D_JIT_X86_SEQ_NOP9 };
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
d_jit_x86_emit_mov_reg_imm32
  B8+rd with the immediate.
*/
int
d_jit_x86_emit_mov_reg_imm32(
    dj_jit_buffer* _buf,
    int            _reg,
    uint32_t       _imm
)
{
    // compact B8+rd id form
    uint8_t op = (uint8_t)(D_JIT_X86_OP_MOV_R_IMM32 + (_reg & 7));
    if (d_jit_emit_u8(_buf,
                      op) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          _imm);
}

/*
d_jit_x86_emit_mov_reg_reg
  As d_jit_x86_emit_mov(_buf, d_jit_x86_reg(_dst), d_jit_x86_reg(_src)).
*/
int
d_jit_x86_emit_mov_reg_reg(
    dj_jit_buffer* _buf,
    int            _dst,
    int            _src
)
{
    return d_jit_x86_emit_mov(_buf,
                              d_jit_x86_reg(_dst),
                              d_jit_x86_reg(_src));
}

/*
d_jit_x86_emit_add_reg_imm32
  As d_jit_x86_emit_alu_imm32(_buf, D_JIT_X86_ALU_ADD, d_jit_x86_reg(_reg),
_imm).
*/
int
d_jit_x86_emit_add_reg_imm32(
    dj_jit_buffer* _buf,
    int            _reg,
    int32_t        _imm
)
{
    return d_jit_x86_emit_alu_imm32(_buf,
                                    D_JIT_X86_ALU_ADD,
                                    d_jit_x86_reg(_reg),
                                    _imm);
}

/*
d_jit_x86_emit_load_arg
  A mov from [ebp + 8 + 4 * _index]: past the saved ebp and the return address.
*/
int
d_jit_x86_emit_load_arg(
    dj_jit_buffer* _buf,
    int            _reg,
    int            _index
)
{
    // mov _reg, [ebp + 8 + 4*_index]
    dj_jit_x86_operand mem = d_jit_x86_mem(D_JIT_X86_REG_EBP,
                                           8 + 4 * _index);

    return d_jit_x86_emit_mov(_buf,
                              d_jit_x86_reg(_reg),
                              mem);
}

/*
d_jit_x86_reg_name
  The name from a table of the eight 32-bit registers, indexed by the number;
"?" outside it.
*/
const char*
d_jit_x86_reg_name(
    int _reg
)
{
    static const char* const names[8] = {
        "eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi"
    };

    return ( (_reg >= 0) &&
             (_reg < 8) ) ? names[_reg] : "?";
}
