/*******************************************************************************
* djinterp [jit]                                                     jit_arm64.c
*
* djinterp AArch64 (ARM64) JIT encoder - implementation (jit_arm64.h).
*   Each emitter packs register and immediate fields into a verified base
* opcode and emits one 32-bit little-endian word. Branch displacements are
* patched by the two relocations at the top, which the shared label facility
* in jit.h invokes on bind.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_arm64.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_arm64.h"  // corresponding header


//==============================================================================
// 1.  RELOCATIONS + FIELD HELPERS
//==============================================================================

/**
 * @brief Patches a b or bl's imm26 field so it reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * The offset is measured from the branch itself, in words.
 */
static
int
d_jit_arm64_reloc_br26(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    long long imm = 0;
    uint32_t  w = 0;
    if (disp & 3)
    {
        return -1;
    }

    imm = disp >> 2;
    if ( (imm < -(1LL << 25)) ||
         (imm > (1LL << 25) - 1) )
    {
        return -1;
    }

    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0x03FFFFFFu) | ((uint32_t)imm & 0x03FFFFFFu);

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Patches the imm19 field (bits 23-5) of a b.cond, cbz or cbnz so it
 *        reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * The offset is measured from the branch itself, in words.
 */
static
int
d_jit_arm64_reloc_br19(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    long long imm = 0;
    uint32_t  w = 0;
    if (disp & 3)
    {
        return -1;
    }

    imm = disp >> 2;
    if ( (imm < -(1LL << 18)) ||
         (imm > (1LL << 18) - 1) )
    {
        return -1;
    }

    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~(0x7FFFFu << 5)) | (((uint32_t)imm & 0x7FFFFu) << 5);

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief ORs the Rd, Rn and Rm fields into a base opcode.
 *
 * @param[in] _base  the base opcode, its register fields zero.
 * @param[in] _rd    the rd register.
 * @param[in] _rn    the rn register.
 * @param[in] _rm    the rm register.
 * @return the word.
 */
static
uint32_t
d_jit_arm64_rrr(
    uint32_t _base,
    int      _rd,
    int      _rn,
    int      _rm
)
{
    return _base
         | ((uint32_t)(_rd & 0x1F) << D_JIT_ARM64_RD_SHIFT)
         | ((uint32_t)(_rn & 0x1F) << D_JIT_ARM64_RN_SHIFT)
         | ((uint32_t)(_rm & 0x1F) << D_JIT_ARM64_RM_SHIFT);
}

/**
 * @brief Emits a move-wide word: movz, movk or movn.
 *
 * @param[in,out] _buf    the buffer.
 * @param[in]     _base   the base opcode.
 * @param[in]     _xd     the xd register.
 * @param[in]     _imm16  the halfword.
 * @param[in]     _shift  its shift: 0, 16, 32 or 48.
 * @return 0 on success, or -1 when the shift is none of those or the word
 *         cannot be appended.
 */
static
int
d_jit_arm64_emit_movw(
    dj_jit_buffer* _buf,
    uint32_t       _base,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
)
{
    uint32_t w = 0;
    if ( (_shift != 0)   &&
         (_shift != 16)  &&
         (_shift != 32)  &&
         (_shift != 48) )
    {
        return -1;
    }

    w = _base
      | ((uint32_t)(_shift / 16) << D_JIT_ARM64_HW_SHIFT)
      | ((uint32_t)_imm16 << D_JIT_ARM64_IMM16_SHIFT)
      | ((uint32_t)(_xd & 0x1F) << D_JIT_ARM64_RD_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}

/**
 * @brief Emits an add, sub or subs immediate word.
 *
 * @param[in,out] _buf    the buffer.
 * @param[in]     _base   the base opcode.
 * @param[in]     _xd     the xd register.
 * @param[in]     _xn     the xn register.
 * @param[in]     _imm12  the immediate, 0 to 4095.
 * @param[in]     _lsl12  nonzero to shift it left by 12.
 * @return 0 on success, or -1 when the immediate exceeds 4095 or the word
 *         cannot be appended.
 */
static
int
d_jit_arm64_emit_addsub_imm(
    dj_jit_buffer* _buf,
    uint32_t       _base,
    int            _xd,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
)
{
    uint32_t w = 0;
    if (_imm12 > 0xFFF)
    {
        return -1;
    }

    w = _base
      | (_lsl12 ? D_JIT_ARM64_SHIFT12_BIT : 0u)
      | (_imm12 << D_JIT_ARM64_IMM12_SHIFT)
      | ((uint32_t)(_xn & 0x1F) << D_JIT_ARM64_RN_SHIFT)
      | ((uint32_t)(_xd & 0x1F) << D_JIT_ARM64_RD_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}

/**
 * @brief Emits a branch word, then records the label's reference to it.
 *
 * @param[in,out] _buf     the buffer.
 * @param[in]     _word    the branch word, its offset zero.
 * @param[in,out] _target  the label.
 * @param[in]     _reloc   the relocation that patches the word.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_arm64_emit_branch(
    dj_jit_buffer*  _buf,
    uint32_t        _word,
    dj_jit_label*   _target,
    dj_jit_reloc_fn _reloc
)
{
    size_t at = _buf->size;
    if (d_jit_emit_u32(_buf,
                       _word) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _target,
                                 at,
                                 _reloc);
}


//==============================================================================
// 2.  NO-OP AND REGISTER MOVE
//==============================================================================

/*
d_jit_arm64_emit_nop
  The word D_JIT_ARM64_OP_NOP.
*/
int
d_jit_arm64_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          D_JIT_ARM64_OP_NOP);
}

/*
d_jit_arm64_emit_mov_reg
  orr Xd, XZR, Xm, the alias the assembler writes for mov.
*/
int
d_jit_arm64_emit_mov_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xm
)
{
    // mov Xd, Xm == orr Xd, XZR, Xm
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_ORR_REG,
                                 _xd,
                                 D_JIT_ARM64_REG_XZR,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}


//==============================================================================
// 3.  MOVE-WIDE IMMEDIATES
//==============================================================================

/*
d_jit_arm64_emit_movz
  A move-wide word: base D_JIT_ARM64_OP_MOVZ.
*/
int
d_jit_arm64_emit_movz(
    dj_jit_buffer* _buf,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
)
{
    return d_jit_arm64_emit_movw(_buf,
                                 D_JIT_ARM64_OP_MOVZ,
                                 _xd,
                                 _imm16,
                                 _shift);
}

/*
d_jit_arm64_emit_movk
  A move-wide word: base D_JIT_ARM64_OP_MOVK.
*/
int
d_jit_arm64_emit_movk(
    dj_jit_buffer* _buf,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
)
{
    return d_jit_arm64_emit_movw(_buf,
                                 D_JIT_ARM64_OP_MOVK,
                                 _xd,
                                 _imm16,
                                 _shift);
}

/*
d_jit_arm64_emit_movn
  A move-wide word: base D_JIT_ARM64_OP_MOVN.
*/
int
d_jit_arm64_emit_movn(
    dj_jit_buffer* _buf,
    int            _xd,
    uint16_t       _imm16,
    unsigned       _shift
)
{
    return d_jit_arm64_emit_movw(_buf,
                                 D_JIT_ARM64_OP_MOVN,
                                 _xd,
                                 _imm16,
                                 _shift);
}

/*
d_jit_arm64_emit_mov_imm
  movz with the low halfword, which also covers 0, then movk for each of the
three higher halfwords that is not zero.
*/
int
d_jit_arm64_emit_mov_imm(
    dj_jit_buffer* _buf,
    int            _xd,
    uint64_t       _value
)
{
    unsigned k = 0;
    // low halfword via movz (also handles value == 0)
    uint16_t lo = (uint16_t)(_value & 0xFFFF);
    if (d_jit_arm64_emit_movz(_buf,
                              _xd,
                              lo,
                              0) != 0)
    {
        return -1;
    }

    // remaining non-zero halfwords via movk
    for (k = 1; k < 4; ++k)
    {
        uint16_t chunk = (uint16_t)((_value >> (16 * k)) & 0xFFFF);
        if (chunk != 0)
        {
            if (d_jit_arm64_emit_movk(_buf,
                                      _xd,
                                      chunk,
                                      16 * k) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}


//==============================================================================
// 4.  ARITHMETIC AND LOGIC (REGISTER)
//==============================================================================

/*
d_jit_arm64_emit_add_reg
  A three-register word: base D_JIT_ARM64_OP_ADD_REG.
*/
int
d_jit_arm64_emit_add_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
)
{
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_ADD_REG,
                                 _xd,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_sub_reg
  A three-register word: base D_JIT_ARM64_OP_SUB_REG.
*/
int
d_jit_arm64_emit_sub_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
)
{
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_SUB_REG,
                                 _xd,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_and_reg
  A three-register word: base D_JIT_ARM64_OP_AND_REG.
*/
int
d_jit_arm64_emit_and_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
)
{
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_AND_REG,
                                 _xd,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_orr_reg
  A three-register word: base D_JIT_ARM64_OP_ORR_REG.
*/
int
d_jit_arm64_emit_orr_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
)
{
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_ORR_REG,
                                 _xd,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_eor_reg
  A three-register word: base D_JIT_ARM64_OP_EOR_REG.
*/
int
d_jit_arm64_emit_eor_reg(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
)
{
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_EOR_REG,
                                 _xd,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_mul
  A three-register word: base D_JIT_ARM64_OP_MUL (madd with XZR as the addend).
*/
int
d_jit_arm64_emit_mul(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    int            _xm
)
{
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_MUL,
                                 _xd,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_cmp_reg
  subs XZR, Xn, Xm, the alias the assembler writes for cmp.
*/
int
d_jit_arm64_emit_cmp_reg(
    dj_jit_buffer* _buf,
    int            _xn,
    int            _xm
)
{
    // cmp Xn, Xm == subs XZR, Xn, Xm
    uint32_t w = d_jit_arm64_rrr(D_JIT_ARM64_OP_SUBS_REG,
                                 D_JIT_ARM64_REG_XZR,
                                 _xn,
                                 _xm);

    return d_jit_emit_u32(_buf,
                          w);
}


//==============================================================================
// 5.  ARITHMETIC (IMMEDIATE)
//==============================================================================

/*
d_jit_arm64_emit_add_imm
  An add/sub immediate word: base D_JIT_ARM64_OP_ADD_IMM.
*/
int
d_jit_arm64_emit_add_imm(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
)
{
    return d_jit_arm64_emit_addsub_imm(_buf,
                                       D_JIT_ARM64_OP_ADD_IMM,
                                       _xd,
                                       _xn,
                                       _imm12,
                                       _lsl12);
}

/*
d_jit_arm64_emit_sub_imm
  An add/sub immediate word: base D_JIT_ARM64_OP_SUB_IMM.
*/
int
d_jit_arm64_emit_sub_imm(
    dj_jit_buffer* _buf,
    int            _xd,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
)
{
    return d_jit_arm64_emit_addsub_imm(_buf,
                                       D_JIT_ARM64_OP_SUB_IMM,
                                       _xd,
                                       _xn,
                                       _imm12,
                                       _lsl12);
}

/*
d_jit_arm64_emit_cmp_imm
  An add/sub immediate word: base D_JIT_ARM64_OP_SUBS_IMM.
*/
int
d_jit_arm64_emit_cmp_imm(
    dj_jit_buffer* _buf,
    int            _xn,
    uint32_t       _imm12,
    int            _lsl12
)
{
    // cmp Xn, #imm == subs XZR, Xn, #imm

    return d_jit_arm64_emit_addsub_imm(_buf,
                                       D_JIT_ARM64_OP_SUBS_IMM,
                                       D_JIT_ARM64_REG_XZR,
                                       _xn,
                                       _imm12,
                                       _lsl12);
}


//==============================================================================
// 6.  LOAD / STORE (UNSIGNED SCALED OFFSET)
//==============================================================================

/*
d_jit_arm64_emit_ldr
  The 64-bit ldr unsigned-offset word: the offset scaled by 8 into imm12. -1
when the offset is not a multiple of 8 or exceeds 32760.
*/
int
d_jit_arm64_emit_ldr(
    dj_jit_buffer* _buf,
    int            _xt,
    int            _xn,
    uint32_t       _offset
)
{
    uint32_t w = 0;
    uint32_t imm12 = 0;
    if ( ((_offset & 7u) != 0) ||
         (_offset > 32760u) )
    {
        return -1;
    }

    imm12 = _offset >> 3;
    w = D_JIT_ARM64_OP_LDR_IMM
      | (imm12 << D_JIT_ARM64_IMM12_SHIFT)
      | ((uint32_t)(_xn & 0x1F) << D_JIT_ARM64_RN_SHIFT)
      | ((uint32_t)(_xt & 0x1F) << D_JIT_ARM64_RD_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_str
  The 64-bit str unsigned-offset word: the offset scaled by 8 into imm12. -1
when the offset is not a multiple of 8 or exceeds 32760.
*/
int
d_jit_arm64_emit_str(
    dj_jit_buffer* _buf,
    int            _xt,
    int            _xn,
    uint32_t       _offset
)
{
    uint32_t w = 0;
    uint32_t imm12 = 0;
    if ( ((_offset & 7u) != 0) ||
         (_offset > 32760u) )
    {
        return -1;
    }

    imm12 = _offset >> 3;
    w = D_JIT_ARM64_OP_STR_IMM
      | (imm12 << D_JIT_ARM64_IMM12_SHIFT)
      | ((uint32_t)(_xn & 0x1F) << D_JIT_ARM64_RN_SHIFT)
      | ((uint32_t)(_xt & 0x1F) << D_JIT_ARM64_RD_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}


//==============================================================================
// 7.  BRANCHES
//==============================================================================

/*
d_jit_arm64_emit_b
  The branch word D_JIT_ARM64_OP_B, linked to the label.
*/
int
d_jit_arm64_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_arm64_emit_branch(_buf,
                                   D_JIT_ARM64_OP_B,
                                   _target,
                                   d_jit_arm64_reloc_br26);
}

/*
d_jit_arm64_emit_bl
  The branch word D_JIT_ARM64_OP_BL, linked to the label.
*/
int
d_jit_arm64_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_arm64_emit_branch(_buf,
                                   D_JIT_ARM64_OP_BL,
                                   _target,
                                   d_jit_arm64_reloc_br26);
}

/*
d_jit_arm64_emit_b_cond
  The b.cond word with the condition in bits 3-0, linked to the label by the
19-bit relocation.
*/
int
d_jit_arm64_emit_b_cond(
    dj_jit_buffer* _buf,
    int            _cc,
    dj_jit_label*  _target
)
{
    uint32_t w = D_JIT_ARM64_OP_B_COND | ((uint32_t)_cc & 0xF);

    return d_jit_arm64_emit_branch(_buf,
                                   w,
                                   _target,
                                   d_jit_arm64_reloc_br19);
}

/*
d_jit_arm64_emit_cbz
  The cbz word with Xt in bits 4-0, linked to the label by the 19-bit
relocation.
*/
int
d_jit_arm64_emit_cbz(
    dj_jit_buffer* _buf,
    int            _xt,
    dj_jit_label*  _target
)
{
    uint32_t w = D_JIT_ARM64_OP_CBZ | ((uint32_t)(_xt & 0x1F));

    return d_jit_arm64_emit_branch(_buf,
                                   w,
                                   _target,
                                   d_jit_arm64_reloc_br19);
}

/*
d_jit_arm64_emit_cbnz
  The cbnz word with Xt in bits 4-0, linked to the label by the 19-bit
relocation.
*/
int
d_jit_arm64_emit_cbnz(
    dj_jit_buffer* _buf,
    int            _xt,
    dj_jit_label*  _target
)
{
    uint32_t w = D_JIT_ARM64_OP_CBNZ | ((uint32_t)(_xt & 0x1F));

    return d_jit_arm64_emit_branch(_buf,
                                   w,
                                   _target,
                                   d_jit_arm64_reloc_br19);
}


//==============================================================================
// 8.  RETURNS AND INDIRECT BRANCHES
//==============================================================================

/*
d_jit_arm64_emit_ret
  The ret word with x30 in Rn.
*/
int
d_jit_arm64_emit_ret(
    dj_jit_buffer* _buf
)
{
    // ret == ret x30
    uint32_t w = D_JIT_ARM64_OP_RET
               | ((uint32_t)D_JIT_ARM64_REG_LR << D_JIT_ARM64_RN_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_ret_reg
  The ret word with Xn in Rn.
*/
int
d_jit_arm64_emit_ret_reg(
    dj_jit_buffer* _buf,
    int            _xn
)
{
    uint32_t w = D_JIT_ARM64_OP_RET
               | ((uint32_t)(_xn & 0x1F) << D_JIT_ARM64_RN_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_br
  The br word with Xn in Rn.
*/
int
d_jit_arm64_emit_br(
    dj_jit_buffer* _buf,
    int            _xn
)
{
    uint32_t w = D_JIT_ARM64_OP_BR
               | ((uint32_t)(_xn & 0x1F) << D_JIT_ARM64_RN_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm64_emit_blr
  The blr word with Xn in Rn.
*/
int
d_jit_arm64_emit_blr(
    dj_jit_buffer* _buf,
    int            _xn
)
{
    uint32_t w = D_JIT_ARM64_OP_BLR
               | ((uint32_t)(_xn & 0x1F) << D_JIT_ARM64_RN_SHIFT);

    return d_jit_emit_u32(_buf,
                          w);
}


//==============================================================================
// 9.  DIAGNOSTICS
//==============================================================================

/*
d_jit_arm64_reg_name
  The name from a table of the 31 registers and sp, indexed by the number; "?"
outside it.
*/
const char*
d_jit_arm64_reg_name(
    int _reg
)
{
    static const char* const names[32] = {
        "x0",  "x1",  "x2",  "x3",  "x4",  "x5",  "x6",  "x7",
        "x8",  "x9",  "x10", "x11", "x12", "x13", "x14", "x15",
        "x16", "x17", "x18", "x19", "x20", "x21", "x22", "x23",
        "x24", "x25", "x26", "x27", "x28", "x29", "x30", "sp"
    };

    return ( (_reg >= 0) &&
             (_reg < 32) ) ? names[_reg] : "?";
}
