/*******************************************************************************
* djinterp [jit]                                                       jit_arm.c
*
* djinterp AArch32 / ARM (A32) JIT encoder - implementation (jit_arm.h).
*   Each emitter packs register and immediate fields into a verified base
* opcode and emits one 32-bit little-endian word. Branch displacements are
* patched by the relocation at the top (PC base is the branch address plus 8,
* per the A32 pipeline), invoked by the shared label facility in jit.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_arm.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_arm.h"  // corresponding header


//==============================================================================
// 1.  RELOCATION + ENCODING HELPERS
//==============================================================================

/**
 * @brief Patches a b, bl or b.cond's imm24 field so it reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * The A32 program counter reads as the branch's address plus 8, so the offset
 * is measured from there, in words.
 */
static
int
d_jit_arm_reloc_br24(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)(_at + 8);
    long long imm = 0;
    uint32_t  w = 0;
    if (disp & 3)
    {
        return -1;
    }

    imm = disp >> 2;
    if ( (imm < -(1LL << 23)) ||
         (imm > (1LL << 23) - 1) )
    {
        return -1;
    }

    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0x00FFFFFFu) | ((uint32_t)imm & 0x00FFFFFFu);

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Encodes a value as an ARM modified immediate, an 8-bit value rotated
 *        right by an even amount.
 *
 * @param[in]  _v    the value.
 * @param[out] _op2  receives the 12-bit operand2: the rotation over the 8-bit
 *                   value.
 * @return 0 when the value has an encoding, -1 when it has none.
 *
 * Tries the sixteen rotations in turn and takes the first that leaves the value
 * in 8 bits.
 */
static
int
d_jit_arm_encode_imm(
    uint32_t  _v,
    uint32_t* _op2
)
{
    unsigned r = 0;
    for (r = 0; r < 16; ++r)
    {
        unsigned k  = 2u * r;
        uint32_t rl = (k == 0) ? _v : ((_v << k) | (_v >> (32 - k)));
        if (rl <= 0xFFu)
        {
            *_op2 = ((uint32_t)r << 8) | rl;

            return 0;
        }
    }

    return -1;
}

/**
 * @brief Assembles a data-processing register word.
 *
 * @param[in] _base  the base opcode, its register fields zero.
 * @param[in] _rd    the rd register.
 * @param[in] _rn    the rn register.
 * @param[in] _rm    the rm register.
 * @return the word.
 */
static
uint32_t
d_jit_arm_dp_reg(
    uint32_t _base,
    int      _rd,
    int      _rn,
    int      _rm
)
{
    return _base
         | ((uint32_t)(_rn & 0xF) << D_JIT_ARM_RN_SHIFT)
         | ((uint32_t)(_rd & 0xF) << D_JIT_ARM_RD_SHIFT)
         | ((uint32_t)(_rm & 0xF) << D_JIT_ARM_RM_SHIFT);
}

/**
 * @brief Emits a data-processing word with a modified immediate.
 *
 * @param[in,out] _buf   the buffer.
 * @param[in]     _base  the base opcode, its fields zero.
 * @param[in]     _rd    the rd register.
 * @param[in]     _rn    the rn register.
 * @param[in]     _imm   the immediate.
 * @return 0 on success, or -1 when the immediate has no modified-immediate
 *         encoding or the word cannot be appended.
 */
static
int
d_jit_arm_emit_dp_imm(
    dj_jit_buffer* _buf,
    uint32_t       _base,
    int            _rd,
    int            _rn,
    uint32_t       _imm
)
{
    uint32_t op2 = 0;
    if (d_jit_arm_encode_imm(_imm,
                             &op2) != 0)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          _base
                          | ((uint32_t)(_rn & 0xF) << D_JIT_ARM_RN_SHIFT)
                          | ((uint32_t)(_rd & 0xF) << D_JIT_ARM_RD_SHIFT)
                          | op2);
}

/**
 * @brief Emits a branch word, then records the label's reference to it.
 *
 * @param[in,out] _buf     the buffer.
 * @param[in]     _word    the branch word, its offset zero.
 * @param[in,out] _target  the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_arm_emit_branch(
    dj_jit_buffer* _buf,
    uint32_t       _word,
    dj_jit_label*  _target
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
                                 d_jit_arm_reloc_br24);
}


//==============================================================================
// 2.  NO-OP AND MOVES
//==============================================================================

/*
d_jit_arm_emit_nop
  The word D_JIT_ARM_OP_NOP.
*/
int
d_jit_arm_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          D_JIT_ARM_OP_NOP);
}

/*
d_jit_arm_emit_mov_reg
  A data-processing register word: base D_JIT_ARM_OP_MOV_REG.
*/
int
d_jit_arm_emit_mov_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rm
)
{
    // mov has no Rn; pass 0

    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_MOV_REG,
                                           _rd,
                                           0,
                                           _rm));
}

/*
d_jit_arm_emit_mov_imm
  A data-processing immediate word: base D_JIT_ARM_OP_MOV_IMM; -1 when the
immediate has no modified-immediate encoding.
*/
int
d_jit_arm_emit_mov_imm(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm
)
{
    return d_jit_arm_emit_dp_imm(_buf,
                                 D_JIT_ARM_OP_MOV_IMM,
                                 _rd,
                                 0,
                                 _imm);
}

/*
d_jit_arm_emit_movw
  The movw word: the halfword split into imm4 (bits 19-16) and imm12.
*/
int
d_jit_arm_emit_movw(
    dj_jit_buffer* _buf,
    int            _rd,
    uint16_t       _imm16
)
{
    uint32_t w = D_JIT_ARM_OP_MOVW
               | (((uint32_t)_imm16 >> 12) << 16)
               | ((uint32_t)(_rd & 0xF) << D_JIT_ARM_RD_SHIFT)
               | ((uint32_t)_imm16 & 0xFFFu);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm_emit_movt
  The movt word: the halfword split into imm4 (bits 19-16) and imm12.
*/
int
d_jit_arm_emit_movt(
    dj_jit_buffer* _buf,
    int            _rd,
    uint16_t       _imm16
)
{
    uint32_t w = D_JIT_ARM_OP_MOVT
               | (((uint32_t)_imm16 >> 12) << 16)
               | ((uint32_t)(_rd & 0xF) << D_JIT_ARM_RD_SHIFT)
               | ((uint32_t)_imm16 & 0xFFFu);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm_emit_mov_imm32
  movw with the low halfword, then movt with the high one only when it is not
zero, since movw clears the high half.
*/
int
d_jit_arm_emit_mov_imm32(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm
)
{
    if (d_jit_arm_emit_movw(_buf,
                            _rd,
                            (uint16_t)(_imm & 0xFFFF)) != 0)
    {
        return -1;
    }

    if ((_imm >> 16) != 0)
    {
        return d_jit_arm_emit_movt(_buf,
                                   _rd,
                                   (uint16_t)(_imm >> 16));
    }

    return 0;
}


//==============================================================================
// 3.  ARITHMETIC AND LOGIC (REGISTER)
//==============================================================================

/*
d_jit_arm_emit_add_reg
  A data-processing register word: base D_JIT_ARM_OP_ADD_REG.
*/
int
d_jit_arm_emit_add_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_ADD_REG,
                                           _rd,
                                           _rn,
                                           _rm));
}

/*
d_jit_arm_emit_sub_reg
  A data-processing register word: base D_JIT_ARM_OP_SUB_REG.
*/
int
d_jit_arm_emit_sub_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_SUB_REG,
                                           _rd,
                                           _rn,
                                           _rm));
}

/*
d_jit_arm_emit_and_reg
  A data-processing register word: base D_JIT_ARM_OP_AND_REG.
*/
int
d_jit_arm_emit_and_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_AND_REG,
                                           _rd,
                                           _rn,
                                           _rm));
}

/*
d_jit_arm_emit_orr_reg
  A data-processing register word: base D_JIT_ARM_OP_ORR_REG.
*/
int
d_jit_arm_emit_orr_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_ORR_REG,
                                           _rd,
                                           _rn,
                                           _rm));
}

/*
d_jit_arm_emit_eor_reg
  A data-processing register word: base D_JIT_ARM_OP_EOR_REG.
*/
int
d_jit_arm_emit_eor_reg(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_EOR_REG,
                                           _rd,
                                           _rn,
                                           _rm));
}

/*
d_jit_arm_emit_mul
  The mul word: Rd in bits 19-16, _rn in the Rm field (bits 3-0) and _rm in the
Rs field (bits 11-8).
*/
int
d_jit_arm_emit_mul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    int            _rm
)
{
    // MUL: Rd[19:16], Rm(=_rn)[3:0], Rs(=_rm)[11:8]; Rd = _rn * _rm
    uint32_t w = D_JIT_ARM_OP_MUL
               | ((uint32_t)(_rd & 0xF) << 16)
               | ((uint32_t)(_rm & 0xF) << 8)
               | ((uint32_t)(_rn & 0xF));

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm_emit_cmp_reg
  A data-processing register word: base D_JIT_ARM_OP_CMP_REG.
*/
int
d_jit_arm_emit_cmp_reg(
    dj_jit_buffer* _buf,
    int            _rn,
    int            _rm
)
{
    // cmp has no Rd; pass 0

    return d_jit_emit_u32(_buf,
                          d_jit_arm_dp_reg(D_JIT_ARM_OP_CMP_REG,
                                           0,
                                           _rn,
                                           _rm));
}


//==============================================================================
// 4.  ARITHMETIC (MODIFIED IMMEDIATE)
//==============================================================================

/*
d_jit_arm_emit_add_imm
  A data-processing immediate word: base D_JIT_ARM_OP_ADD_IMM; -1 when the
immediate has no modified-immediate encoding.
*/
int
d_jit_arm_emit_add_imm(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    uint32_t       _imm
)
{
    return d_jit_arm_emit_dp_imm(_buf,
                                 D_JIT_ARM_OP_ADD_IMM,
                                 _rd,
                                 _rn,
                                 _imm);
}

/*
d_jit_arm_emit_sub_imm
  A data-processing immediate word: base D_JIT_ARM_OP_SUB_IMM; -1 when the
immediate has no modified-immediate encoding.
*/
int
d_jit_arm_emit_sub_imm(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rn,
    uint32_t       _imm
)
{
    return d_jit_arm_emit_dp_imm(_buf,
                                 D_JIT_ARM_OP_SUB_IMM,
                                 _rd,
                                 _rn,
                                 _imm);
}

/*
d_jit_arm_emit_cmp_imm
  A data-processing immediate word: base D_JIT_ARM_OP_CMP_IMM; -1 when the
immediate has no modified-immediate encoding.
*/
int
d_jit_arm_emit_cmp_imm(
    dj_jit_buffer* _buf,
    int            _rn,
    uint32_t       _imm
)
{
    return d_jit_arm_emit_dp_imm(_buf,
                                 D_JIT_ARM_OP_CMP_IMM,
                                 0,
                                 _rn,
                                 _imm);
}


//==============================================================================
// 5.  LOAD / STORE (IMMEDIATE OFFSET)
//==============================================================================

/*
d_jit_arm_emit_ldr
  The ldr immediate word with the offset in imm12, added (U set). -1 when the
offset exceeds 4095.
*/
int
d_jit_arm_emit_ldr(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rn,
    uint32_t       _offset
)
{
    uint32_t w = 0;
    if (_offset > 0xFFFu)
    {
        return -1;
    }

    w = D_JIT_ARM_OP_LDR_IMM
      | ((uint32_t)(_rn & 0xF) << D_JIT_ARM_RN_SHIFT)
      | ((uint32_t)(_rt & 0xF) << D_JIT_ARM_RD_SHIFT)
      | (_offset & 0xFFFu);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_arm_emit_str
  The str immediate word with the offset in imm12, added (U set). -1 when the
offset exceeds 4095.
*/
int
d_jit_arm_emit_str(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rn,
    uint32_t       _offset
)
{
    uint32_t w = 0;
    if (_offset > 0xFFFu)
    {
        return -1;
    }

    w = D_JIT_ARM_OP_STR_IMM
      | ((uint32_t)(_rn & 0xF) << D_JIT_ARM_RN_SHIFT)
      | ((uint32_t)(_rt & 0xF) << D_JIT_ARM_RD_SHIFT)
      | (_offset & 0xFFFu);

    return d_jit_emit_u32(_buf,
                          w);
}


//==============================================================================
// 6.  STACK (REGISTER-LIST)
//==============================================================================

/*
d_jit_arm_emit_push
  The word D_JIT_ARM_OP_PUSH | (_reglist & 0xFFFFu).
*/
int
d_jit_arm_emit_push(
    dj_jit_buffer* _buf,
    unsigned       _reglist
)
{
    return d_jit_emit_u32(_buf,
                          D_JIT_ARM_OP_PUSH | (_reglist & 0xFFFFu));
}

/*
d_jit_arm_emit_pop
  The word D_JIT_ARM_OP_POP | (_reglist & 0xFFFFu).
*/
int
d_jit_arm_emit_pop(
    dj_jit_buffer* _buf,
    unsigned       _reglist
)
{
    return d_jit_emit_u32(_buf,
                          D_JIT_ARM_OP_POP | (_reglist & 0xFFFFu));
}


//==============================================================================
// 7.  BRANCHES
//==============================================================================

/*
d_jit_arm_emit_b
  The branch word D_JIT_ARM_OP_B, linked to the label.
*/
int
d_jit_arm_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_arm_emit_branch(_buf,
                                 D_JIT_ARM_OP_B,
                                 _target);
}

/*
d_jit_arm_emit_bl
  The branch word D_JIT_ARM_OP_BL, linked to the label.
*/
int
d_jit_arm_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_arm_emit_branch(_buf,
                                 D_JIT_ARM_OP_BL,
                                 _target);
}

/*
d_jit_arm_emit_b_cond
  The b word with the condition in bits 31-28, linked to the label.
*/
int
d_jit_arm_emit_b_cond(
    dj_jit_buffer* _buf,
    int            _cc,
    dj_jit_label*  _target
)
{
    uint32_t w = D_JIT_ARM_OP_B_COND
               | ((uint32_t)(_cc & 0xF) << D_JIT_ARM_COND_SHIFT);

    return d_jit_arm_emit_branch(_buf,
                                 w,
                                 _target);
}

/*
d_jit_arm_emit_bx
  The word D_JIT_ARM_OP_BX | (uint32_t)(_rm & 0xF).
*/
int
d_jit_arm_emit_bx(
    dj_jit_buffer* _buf,
    int            _rm
)
{
    return d_jit_emit_u32(_buf,
                          D_JIT_ARM_OP_BX | (uint32_t)(_rm & 0xF));
}


//==============================================================================
// 8.  DIAGNOSTICS
//==============================================================================

/*
d_jit_arm_reg_name
  The name from a table of the sixteen core registers, indexed by the number;
"?" outside it.
*/
const char*
d_jit_arm_reg_name(
    int _reg
)
{
    static const char* const names[16] = {
        "r0",  "r1",  "r2",  "r3",  "r4",  "r5",  "r6",  "r7",
        "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"
    };

    return ( (_reg >= 0) &&
             (_reg < 16) ) ? names[_reg] : "?";
}
