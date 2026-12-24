/*******************************************************************************
* djinterp [jit]                                                       jit_ppc.c
*
* djinterp PowerPC (PPC32 / PPC64) JIT encoder - implementation (jit_ppc.h).
*   Emitters assemble each instruction through the shared form encoders (X/XO,
* D, M, MD, DS) and emit one 32-bit little-endian word. The two relocations at
* the top patch branch displacements - I-form (b/bl, +/-32 MB) and B-form (bc,
* +/-32 KB) - both PC-relative to the branch and invoked by the label facility
* in jit.h. PowerPC has no delay slots, so nothing follows a branch implicitly.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_ppc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_ppc.h"  // corresponding header


//==============================================================================
// 1.  RELOCATIONS + FORM ENCODERS
//==============================================================================

/**
 * @brief Patches an I-form branch's (b or bl) 24-bit displacement so it reaches
 *        the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the branch itself, in words.
 */
static
int
d_jit_ppc_reloc_b(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    uint32_t  w = 0;
    if (disp & 3)
    {
        return -1;
    }

    if ( (disp < -33554432) ||
         (disp > 33554428) )
    {
        return -1;
    }

    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0x03FFFFFCu) | ((uint32_t)disp & 0x03FFFFFCu);

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Patches a B-form branch's (bc) 14-bit displacement so it reaches the
 *        target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the branch itself, in words.
 */
static
int
d_jit_ppc_reloc_bc(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    uint32_t  w = 0;
    if (disp & 3)
    {
        return -1;
    }

    if ( (disp < -32768) ||
         (disp > 32764) )
    {
        return -1;
    }

    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0x0000FFFCu) | ((uint32_t)disp & 0x0000FFFCu);

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Assembles an X- or XO-form word.
 *
 * @param[in] _op  the primary opcode.
 * @param[in] _a   the first register field (RT or RS).
 * @param[in] _b   the second (RA).
 * @param[in] _c   the third (RB).
 * @param[in] _xo  the extended opcode, OE folded in.
 * @param[in] _rc  the Rc bit.
 * @return the word.
 */
static
uint32_t
d_jit_ppc_x(
    uint32_t _op,
    int      _a,
    int      _b,
    int      _c,
    uint32_t _xo,
    int      _rc
)
{
    return ((_op & 0x3Fu) << 26)
         | (((uint32_t)_a & 0x1F) << 21)
         | (((uint32_t)_b & 0x1F) << 16)
         | (((uint32_t)_c & 0x1F) << 11)
         | ((_xo & 0x3FFu) << 1)
         | ((uint32_t)_rc & 1u);
}

/**
 * @brief Assembles a D-form word.
 *
 * @param[in] _op   the primary opcode.
 * @param[in] _a    the first register field (RT or RS).
 * @param[in] _b    the second (RA).
 * @param[in] _imm  the immediate; its low 16 bits are used.
 * @return the word.
 */
static
uint32_t
d_jit_ppc_d(
    uint32_t _op,
    int      _a,
    int      _b,
    int32_t  _imm
)
{
    return ((_op & 0x3Fu) << 26)
         | (((uint32_t)_a & 0x1F) << 21)
         | (((uint32_t)_b & 0x1F) << 16)
         | ((uint32_t)_imm & 0xFFFFu);
}

/**
 * @brief Assembles an M-form (rotate word) word.
 *
 * @param[in] _op  the primary opcode.
 * @param[in] _rs  the rs register.
 * @param[in] _ra  the ra register.
 * @param[in] _sh  the rotate amount.
 * @param[in] _mb  the mask's first bit.
 * @param[in] _me  the mask's last bit.
 * @param[in] _rc  the Rc bit.
 * @return the word.
 */
static
uint32_t
d_jit_ppc_m(
    uint32_t _op,
    int      _rs,
    int      _ra,
    unsigned _sh,
    unsigned _mb,
    unsigned _me,
    int      _rc
)
{
    return ((_op & 0x3Fu) << 26)
         | (((uint32_t)_rs & 0x1F) << 21)
         | (((uint32_t)_ra & 0x1F) << 16)
         | ((_sh & 0x1Fu) << 11)
         | ((_mb & 0x1Fu) << 6)
         | ((_me & 0x1Fu) << 1)
         | ((uint32_t)_rc & 1u);
}

/**
 * @brief Assembles an MD-form (rotate doubleword) word.
 *
 * @param[in] _rs    the rs register.
 * @param[in] _ra    the ra register.
 * @param[in] _sh    the 6-bit rotate amount, split across its two fields.
 * @param[in] _mask  the 6-bit mask bound, mb or me; MD form stores its high bit
 *                   last.
 * @param[in] _xo    the 3-bit extended opcode.
 * @param[in] _rc    the Rc bit.
 * @return the word.
 */
static
uint32_t
d_jit_ppc_md(
    int      _rs,
    int      _ra,
    unsigned _sh,
    unsigned _mask,
    unsigned _xo,
    int      _rc
)
{
    uint32_t mf = (((_mask & 0x1Fu) << 1) | ((_mask >> 5) & 1u));

    return ((uint32_t)30 << 26)
         | (((uint32_t)_rs & 0x1F) << 21)
         | (((uint32_t)_ra & 0x1F) << 16)
         | ((_sh & 0x1Fu) << 11)
         | (mf << 5)
         | ((_xo & 7u) << 2)
         | (((_sh >> 5) & 1u) << 1)
         | ((uint32_t)_rc & 1u);
}

/**
 * @brief Assembles a DS-form word (the ld and std family).
 *
 * @param[in] _op  the primary opcode.
 * @param[in] _rt  the rt register.
 * @param[in] _ra  the ra register.
 * @param[in] _d   the displacement, a multiple of 4.
 * @param[in] _xo  the 2-bit extended opcode.
 * @return the word.
 */
static
uint32_t
d_jit_ppc_ds(
    uint32_t _op,
    int      _rt,
    int      _ra,
    int32_t  _d,
    unsigned _xo
)
{
    return ((_op & 0x3Fu) << 26)
         | (((uint32_t)_rt & 0x1F) << 21)
         | (((uint32_t)_ra & 0x1F) << 16)
         | ((uint32_t)_d & 0xFFFCu)
         | (_xo & 3u);
}

/**
 * @brief Says whether a value fits 16 signed bits.
 *
 * @param[in] _v  the value.
 * @return 1 when it fits, 0 when it does not.
 */
static
int
d_jit_ppc_fits_s16(
    int32_t _v
)
{
    return ( (_v >= -32768) &&
             (_v <= 32767) );
}

/**
 * @brief Emits a D-form word whose immediate is signed.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op   the primary opcode.
 * @param[in]     _a    the first register field (RT or RS).
 * @param[in]     _b    the second (RA).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 if the immediate does not fit in 16 bits or the
 *         buffer does not take the word.
 */
static
int
d_jit_ppc_emit_d_signed(
    dj_jit_buffer* _buf,
    int            _op,
    int            _a,
    int            _b,
    int32_t        _imm
)
{
    if (!d_jit_ppc_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_d(_op,
                                      _a,
                                      _b,
                                      _imm));
}

/**
 * @brief Emits a D-form word whose immediate is unsigned.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op   the primary opcode.
 * @param[in]     _a    the first register field (RT or RS).
 * @param[in]     _b    the second (RA).
 * @param[in]     _imm  the immediate.
 * @return 0 on success, or -1 if the immediate does not fit in 16 bits or the
 *         buffer does not take the word.
 */
static
int
d_jit_ppc_emit_d_unsigned(
    dj_jit_buffer* _buf,
    int            _op,
    int            _a,
    int            _b,
    uint32_t       _imm
)
{
    if (_imm > 0xFFFFu)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_d(_op,
                                      _a,
                                      _b,
                                      (int32_t)_imm));
}

/**
 * @brief Emits an I-form branch (b or bl), then records the label's reference
 *        to it.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _lk   the LK bit: 1 for bl.
 * @param[in,out] _t    the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_ppc_br(
    dj_jit_buffer* _buf,
    unsigned       _lk,
    dj_jit_label*  _t
)
{
    size_t   at = _buf->size;
    uint32_t w  = ((uint32_t)18 << 26) | (_lk & 1u);
    if (d_jit_emit_u32(_buf,
                       w) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _t,
                                 at,
                                 d_jit_ppc_reloc_b);
}

/**
 * @brief Emits a B-form branch (bc), then records the label's reference to it.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _bo   the BO field.
 * @param[in]     _bi   the BI field.
 * @param[in,out] _t    the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_ppc_bcond(
    dj_jit_buffer* _buf,
    unsigned       _bo,
    unsigned       _bi,
    dj_jit_label*  _t
)
{
    size_t   at = _buf->size;
    uint32_t w  = ((uint32_t)16 << 26) | ((_bo & 0x1Fu) << 21)
                | ((_bi & 0x1Fu) << 16);
    if (d_jit_emit_u32(_buf,
                       w) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _t,
                                 at,
                                 d_jit_ppc_reloc_bc);
}


//==============================================================================
// 2.  ARITHMETIC (XO-FORM) AND IMMEDIATE (D-FORM)
//==============================================================================

/*
d_jit_ppc_emit_add
  An X/XO-form word: opcode 31, extended opcode 266.
*/
int
d_jit_ppc_emit_add(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      266,
                                      0));
}

/*
d_jit_ppc_emit_subf
  An X/XO-form word: opcode 31, extended opcode 40.
*/
int
d_jit_ppc_emit_subf(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      40,
                                      0));
}

/*
d_jit_ppc_emit_addc
  An X/XO-form word: opcode 31, extended opcode 10.
*/
int
d_jit_ppc_emit_addc(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      10,
                                      0));
}

/*
d_jit_ppc_emit_adde
  An X/XO-form word: opcode 31, extended opcode 138.
*/
int
d_jit_ppc_emit_adde(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      138,
                                      0));
}

/*
d_jit_ppc_emit_subfc
  An X/XO-form word: opcode 31, extended opcode 8.
*/
int
d_jit_ppc_emit_subfc(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      8,
                                      0));
}

/*
d_jit_ppc_emit_subfe
  An X/XO-form word: opcode 31, extended opcode 136.
*/
int
d_jit_ppc_emit_subfe(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      136,
                                      0));
}

/*
d_jit_ppc_emit_mullw
  An X/XO-form word: opcode 31, extended opcode 235.
*/
int
d_jit_ppc_emit_mullw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      235,
                                      0));
}

/*
d_jit_ppc_emit_mulhw
  An X/XO-form word: opcode 31, extended opcode 75.
*/
int
d_jit_ppc_emit_mulhw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      75,
                                      0));
}

/*
d_jit_ppc_emit_mulhwu
  An X/XO-form word: opcode 31, extended opcode 11.
*/
int
d_jit_ppc_emit_mulhwu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      11,
                                      0));
}

/*
d_jit_ppc_emit_divw
  An X/XO-form word: opcode 31, extended opcode 491.
*/
int
d_jit_ppc_emit_divw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      491,
                                      0));
}

/*
d_jit_ppc_emit_divwu
  An X/XO-form word: opcode 31, extended opcode 459.
*/
int
d_jit_ppc_emit_divwu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      459,
                                      0));
}

/*
d_jit_ppc_emit_neg
  An X/XO-form word: opcode 31, extended opcode 104.
*/
int
d_jit_ppc_emit_neg(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      0,
                                      104,
                                      0));
}

/*
d_jit_ppc_emit_addi
  A D-form word: opcode 14.
*/
int
d_jit_ppc_emit_addi(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   14,
                                   _rt,
                                   _ra,
                                   _si);
}

/*
d_jit_ppc_emit_addis
  A D-form word: opcode 15.
*/
int
d_jit_ppc_emit_addis(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   15,
                                   _rt,
                                   _ra,
                                   _si);
}

/*
d_jit_ppc_emit_addic
  A D-form word: opcode 12.
*/
int
d_jit_ppc_emit_addic(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   12,
                                   _rt,
                                   _ra,
                                   _si);
}

/*
d_jit_ppc_emit_subfic
  A D-form word: opcode 8.
*/
int
d_jit_ppc_emit_subfic(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   8,
                                   _rt,
                                   _ra,
                                   _si);
}

/*
d_jit_ppc_emit_mulli
  A D-form word: opcode 7.
*/
int
d_jit_ppc_emit_mulli(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _si
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   7,
                                   _rt,
                                   _ra,
                                   _si);
}


//==============================================================================
// 3.  LOGICAL
//==============================================================================

/*
d_jit_ppc_emit_and
  An X/XO-form word: opcode 31, extended opcode 28.
*/
int
d_jit_ppc_emit_and(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      28,
                                      0));
}

/*
d_jit_ppc_emit_or
  An X/XO-form word: opcode 31, extended opcode 444.
*/
int
d_jit_ppc_emit_or(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      444,
                                      0));
}

/*
d_jit_ppc_emit_xor
  An X/XO-form word: opcode 31, extended opcode 316.
*/
int
d_jit_ppc_emit_xor(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      316,
                                      0));
}

/*
d_jit_ppc_emit_nand
  An X/XO-form word: opcode 31, extended opcode 476.
*/
int
d_jit_ppc_emit_nand(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      476,
                                      0));
}

/*
d_jit_ppc_emit_nor
  An X/XO-form word: opcode 31, extended opcode 124.
*/
int
d_jit_ppc_emit_nor(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      124,
                                      0));
}

/*
d_jit_ppc_emit_andc
  An X/XO-form word: opcode 31, extended opcode 60.
*/
int
d_jit_ppc_emit_andc(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      60,
                                      0));
}

/*
d_jit_ppc_emit_orc
  An X/XO-form word: opcode 31, extended opcode 412.
*/
int
d_jit_ppc_emit_orc(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      412,
                                      0));
}

/*
d_jit_ppc_emit_eqv
  An X/XO-form word: opcode 31, extended opcode 284.
*/
int
d_jit_ppc_emit_eqv(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      284,
                                      0));
}

/*
d_jit_ppc_emit_andi_
  A D-form word: opcode 28.
*/
int
d_jit_ppc_emit_andi_(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     28,
                                     _rs,
                                     _ra,
                                     _ui);
}

/*
d_jit_ppc_emit_andis_
  A D-form word: opcode 29.
*/
int
d_jit_ppc_emit_andis_(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     29,
                                     _rs,
                                     _ra,
                                     _ui);
}

/*
d_jit_ppc_emit_ori
  A D-form word: opcode 24.
*/
int
d_jit_ppc_emit_ori(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     24,
                                     _rs,
                                     _ra,
                                     _ui);
}

/*
d_jit_ppc_emit_oris
  A D-form word: opcode 25.
*/
int
d_jit_ppc_emit_oris(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     25,
                                     _rs,
                                     _ra,
                                     _ui);
}

/*
d_jit_ppc_emit_xori
  A D-form word: opcode 26.
*/
int
d_jit_ppc_emit_xori(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     26,
                                     _rs,
                                     _ra,
                                     _ui);
}

/*
d_jit_ppc_emit_xoris
  A D-form word: opcode 27.
*/
int
d_jit_ppc_emit_xoris(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     27,
                                     _rs,
                                     _ra,
                                     _ui);
}


//==============================================================================
// 4.  SIGN-EXTEND / CLZ / SHIFTS
//==============================================================================

/*
d_jit_ppc_emit_extsb
  An X/XO-form word: opcode 31, extended opcode 954.
*/
int
d_jit_ppc_emit_extsb(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      0,
                                      954,
                                      0));
}

/*
d_jit_ppc_emit_extsh
  An X/XO-form word: opcode 31, extended opcode 922.
*/
int
d_jit_ppc_emit_extsh(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      0,
                                      922,
                                      0));
}

/*
d_jit_ppc_emit_cntlzw
  An X/XO-form word: opcode 31, extended opcode 26.
*/
int
d_jit_ppc_emit_cntlzw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      0,
                                      26,
                                      0));
}

/*
d_jit_ppc_emit_slw
  An X/XO-form word: opcode 31, extended opcode 24.
*/
int
d_jit_ppc_emit_slw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      24,
                                      0));
}

/*
d_jit_ppc_emit_srw
  An X/XO-form word: opcode 31, extended opcode 536.
*/
int
d_jit_ppc_emit_srw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      536,
                                      0));
}

/*
d_jit_ppc_emit_sraw
  An X/XO-form word: opcode 31, extended opcode 792.
*/
int
d_jit_ppc_emit_sraw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      792,
                                      0));
}

/*
d_jit_ppc_emit_srawi
  An X/XO-form word: opcode 31, extended opcode 824. -1 when _sh exceeds 31.
*/
int
d_jit_ppc_emit_srawi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh
)
{
    if (_sh > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      (int)_sh,
                                      824,
                                      0));
}


//==============================================================================
// 5.  ROTATE-AND-MASK (M-FORM)
//==============================================================================

/*
d_jit_ppc_emit_rlwinm
  An M-form word: opcode 21.
*/
int
d_jit_ppc_emit_rlwinm(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb,
    unsigned       _me
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_m(21,
                                      _rs,
                                      _ra,
                                      _sh,
                                      _mb,
                                      _me,
                                      0));
}

/*
d_jit_ppc_emit_rlwimi
  An M-form word: opcode 20.
*/
int
d_jit_ppc_emit_rlwimi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mb,
    unsigned       _me
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_m(20,
                                      _rs,
                                      _ra,
                                      _sh,
                                      _mb,
                                      _me,
                                      0));
}

/*
d_jit_ppc_emit_rlwnm
  An M-form word: opcode 23.
*/
int
d_jit_ppc_emit_rlwnm(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb,
    unsigned       _mb,
    unsigned       _me
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_m(23,
                                      _rs,
                                      _ra,
                                      (unsigned)_rb,
                                      _mb,
                                      _me,
                                      0));
}


//==============================================================================
// 6.  LOADS / STORES
//==============================================================================

/*
d_jit_ppc_emit_lbz
  A D-form word: opcode 34.
*/
int
d_jit_ppc_emit_lbz(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   34,
                                   _rt,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_lhz
  A D-form word: opcode 40.
*/
int
d_jit_ppc_emit_lhz(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   40,
                                   _rt,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_lha
  A D-form word: opcode 42.
*/
int
d_jit_ppc_emit_lha(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   42,
                                   _rt,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_lwz
  A D-form word: opcode 32.
*/
int
d_jit_ppc_emit_lwz(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   32,
                                   _rt,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_lbzu
  A D-form word: opcode 35.
*/
int
d_jit_ppc_emit_lbzu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   35,
                                   _rt,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_lwzu
  A D-form word: opcode 33.
*/
int
d_jit_ppc_emit_lwzu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   33,
                                   _rt,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_lbzx
  An X/XO-form word: opcode 31, extended opcode 87.
*/
int
d_jit_ppc_emit_lbzx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      87,
                                      0));
}

/*
d_jit_ppc_emit_lhzx
  An X/XO-form word: opcode 31, extended opcode 279.
*/
int
d_jit_ppc_emit_lhzx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      279,
                                      0));
}

/*
d_jit_ppc_emit_lwzx
  An X/XO-form word: opcode 31, extended opcode 23.
*/
int
d_jit_ppc_emit_lwzx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      23,
                                      0));
}

/*
d_jit_ppc_emit_stb
  A D-form word: opcode 38.
*/
int
d_jit_ppc_emit_stb(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   38,
                                   _rs,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_sth
  A D-form word: opcode 44.
*/
int
d_jit_ppc_emit_sth(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   44,
                                   _rs,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_stw
  A D-form word: opcode 36.
*/
int
d_jit_ppc_emit_stw(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   36,
                                   _rs,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_stwu
  A D-form word: opcode 37.
*/
int
d_jit_ppc_emit_stwu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   37,
                                   _rs,
                                   _ra,
                                   _d);
}

/*
d_jit_ppc_emit_stbx
  An X/XO-form word: opcode 31, extended opcode 215.
*/
int
d_jit_ppc_emit_stbx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      215,
                                      0));
}

/*
d_jit_ppc_emit_sthx
  An X/XO-form word: opcode 31, extended opcode 407.
*/
int
d_jit_ppc_emit_sthx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      407,
                                      0));
}

/*
d_jit_ppc_emit_stwx
  An X/XO-form word: opcode 31, extended opcode 151.
*/
int
d_jit_ppc_emit_stwx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      151,
                                      0));
}


//==============================================================================
// 7.  COMPARES
//==============================================================================

/*
d_jit_ppc_emit_cmpw
  An X/XO-form word: opcode 31, extended opcode 0.
*/
int
d_jit_ppc_emit_cmpw(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      (_crf & 7) << 2,
                                      _ra,
                                      _rb,
                                      0,
                                      0));
}

/*
d_jit_ppc_emit_cmpwi
  A D-form word: opcode 11.
*/
int
d_jit_ppc_emit_cmpwi(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    int32_t        _si
)
{
    return d_jit_ppc_emit_d_signed(_buf,
                                   11,
                                   (_crf & 7) << 2,
                                   _ra,
                                   _si);
}

/*
d_jit_ppc_emit_cmplw
  An X/XO-form word: opcode 31, extended opcode 32.
*/
int
d_jit_ppc_emit_cmplw(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      (_crf & 7) << 2,
                                      _ra,
                                      _rb,
                                      32,
                                      0));
}

/*
d_jit_ppc_emit_cmplwi
  A D-form word: opcode 10.
*/
int
d_jit_ppc_emit_cmplwi(
    dj_jit_buffer* _buf,
    int            _crf,
    int            _ra,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     10,
                                     (_crf & 7) << 2,
                                     _ra,
                                     _ui);
}


//==============================================================================
// 8.  BRANCHES
//==============================================================================

/*
d_jit_ppc_emit_b
  An I-form branch (opcode 18), LK 0, linked to the label.
*/
int
d_jit_ppc_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_br(_buf,
                        0,
                        _target);
}

/*
d_jit_ppc_emit_bl
  An I-form branch (opcode 18), LK 1, linked to the label.
*/
int
d_jit_ppc_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_br(_buf,
                        1,
                        _target);
}

/*
d_jit_ppc_emit_bc
  A B-form branch (opcode 16), BO _bo and BI _bi, linked to the label.
*/
int
d_jit_ppc_emit_bc(
    dj_jit_buffer* _buf,
    unsigned       _bo,
    unsigned       _bi,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           _bo,
                           _bi,
                           _target);
}

/*
d_jit_ppc_emit_beq
  A B-form branch (opcode 16), BO 12 and BI (unsigned)((_crf & 7) * 4 + 2),
linked to the label.
*/
int
d_jit_ppc_emit_beq(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           12,
                           (unsigned)((_crf & 7) * 4 + 2),
                           _target);
}

/*
d_jit_ppc_emit_bne
  A B-form branch (opcode 16), BO 4 and BI (unsigned)((_crf & 7) * 4 + 2),
linked to the label.
*/
int
d_jit_ppc_emit_bne(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           4,
                           (unsigned)((_crf & 7) * 4 + 2),
                           _target);
}

/*
d_jit_ppc_emit_blt
  A B-form branch (opcode 16), BO 12 and BI (unsigned)((_crf & 7) * 4 + 0),
linked to the label.
*/
int
d_jit_ppc_emit_blt(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           12,
                           (unsigned)((_crf & 7) * 4 + 0),
                           _target);
}

/*
d_jit_ppc_emit_bge
  A B-form branch (opcode 16), BO 4 and BI (unsigned)((_crf & 7) * 4 + 0),
linked to the label.
*/
int
d_jit_ppc_emit_bge(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           4,
                           (unsigned)((_crf & 7) * 4 + 0),
                           _target);
}

/*
d_jit_ppc_emit_bgt
  A B-form branch (opcode 16), BO 12 and BI (unsigned)((_crf & 7) * 4 + 1),
linked to the label.
*/
int
d_jit_ppc_emit_bgt(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           12,
                           (unsigned)((_crf & 7) * 4 + 1),
                           _target);
}

/*
d_jit_ppc_emit_ble
  A B-form branch (opcode 16), BO 4 and BI (unsigned)((_crf & 7) * 4 + 1),
linked to the label.
*/
int
d_jit_ppc_emit_ble(
    dj_jit_buffer* _buf,
    int            _crf,
    dj_jit_label*  _target
)
{
    return d_jit_ppc_bcond(_buf,
                           4,
                           (unsigned)((_crf & 7) * 4 + 1),
                           _target);
}

/*
d_jit_ppc_emit_blr
  The word 0x4E800020u.
*/
int
d_jit_ppc_emit_blr(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          0x4E800020u);
}

/*
d_jit_ppc_emit_bctr
  The word 0x4E800420u.
*/
int
d_jit_ppc_emit_bctr(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          0x4E800420u);
}

/*
d_jit_ppc_emit_bctrl
  The word 0x4E800421u.
*/
int
d_jit_ppc_emit_bctrl(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          0x4E800421u);
}


//==============================================================================
// 9.  LINK / COUNT REGISTER MOVES
//==============================================================================

/*
d_jit_ppc_emit_mflr
  The word 0x7C0802A6u | (((uint32_t)_rt & 0x1F) << 21).
*/
int
d_jit_ppc_emit_mflr(
    dj_jit_buffer* _buf,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          0x7C0802A6u | (((uint32_t)_rt & 0x1F) << 21));
}

/*
d_jit_ppc_emit_mtlr
  The word 0x7C0803A6u | (((uint32_t)_rs & 0x1F) << 21).
*/
int
d_jit_ppc_emit_mtlr(
    dj_jit_buffer* _buf,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          0x7C0803A6u | (((uint32_t)_rs & 0x1F) << 21));
}

/*
d_jit_ppc_emit_mfctr
  The word 0x7C0902A6u | (((uint32_t)_rt & 0x1F) << 21).
*/
int
d_jit_ppc_emit_mfctr(
    dj_jit_buffer* _buf,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          0x7C0902A6u | (((uint32_t)_rt & 0x1F) << 21));
}

/*
d_jit_ppc_emit_mtctr
  The word 0x7C0903A6u | (((uint32_t)_rs & 0x1F) << 21).
*/
int
d_jit_ppc_emit_mtctr(
    dj_jit_buffer* _buf,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          0x7C0903A6u | (((uint32_t)_rs & 0x1F) << 21));
}


//==============================================================================
// 10. PSEUDO-INSTRUCTIONS
//==============================================================================

/*
d_jit_ppc_emit_mr
  An X/XO-form word: opcode 31, extended opcode 444.
*/
int
d_jit_ppc_emit_mr(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rs,
                                      444,
                                      0));
}

/*
d_jit_ppc_emit_li
  addi from 0 (li) when the value fits 16 signed bits; otherwise addis from 0
(lis) with the high half, then ori with the low half unless it is 0.
*/
int
d_jit_ppc_emit_li(
    dj_jit_buffer* _buf,
    int            _rt,
    int32_t        _imm
)
{
    if (d_jit_ppc_fits_s16(_imm))
    {
        return d_jit_emit_u32(_buf,
                              d_jit_ppc_d(14,
                                          _rt,
                                          0,
                                          _imm));
    }

    {
        uint32_t u  = (uint32_t)_imm;
        int32_t  hi = (int32_t)((u >> 16) & 0xFFFFu);
        int32_t  lo = (int32_t)(u & 0xFFFFu);
        if (d_jit_emit_u32(_buf,
                           d_jit_ppc_d(15,
                                       _rt,
                                       0,
                                       hi)) != 0)
        {
            return -1;
        }

        if (lo == 0)
        {
            return 0;
        }

        return d_jit_emit_u32(_buf,
                              d_jit_ppc_d(24,
                                          _rt,
                                          _rt,
                                          lo));
    }
}

/*
d_jit_ppc_emit_lis
  A D-form word: opcode 15.
*/
int
d_jit_ppc_emit_lis(
    dj_jit_buffer* _buf,
    int            _rt,
    uint32_t       _ui
)
{
    return d_jit_ppc_emit_d_unsigned(_buf,
                                     15,
                                     _rt,
                                     0,
                                     _ui);
}

/*
d_jit_ppc_emit_nop
  The word 0x60000000u.
*/
int
d_jit_ppc_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          0x60000000u);   // ori 0, 0, 0
}


//==============================================================================
// 11. PPC64-ONLY (INVALID ON A 32-BIT TARGET)
//==============================================================================

/*
d_jit_ppc_emit_mulld
  An X/XO-form word: opcode 31, extended opcode 233.
*/
int
d_jit_ppc_emit_mulld(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      233,
                                      0));
}

/*
d_jit_ppc_emit_mulhd
  An X/XO-form word: opcode 31, extended opcode 73.
*/
int
d_jit_ppc_emit_mulhd(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      73,
                                      0));
}

/*
d_jit_ppc_emit_divd
  An X/XO-form word: opcode 31, extended opcode 489.
*/
int
d_jit_ppc_emit_divd(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      489,
                                      0));
}

/*
d_jit_ppc_emit_divdu
  An X/XO-form word: opcode 31, extended opcode 457.
*/
int
d_jit_ppc_emit_divdu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      457,
                                      0));
}

/*
d_jit_ppc_emit_extsw
  An X/XO-form word: opcode 31, extended opcode 986.
*/
int
d_jit_ppc_emit_extsw(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      0,
                                      986,
                                      0));
}

/*
d_jit_ppc_emit_cntlzd
  An X/XO-form word: opcode 31, extended opcode 58.
*/
int
d_jit_ppc_emit_cntlzd(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      0,
                                      58,
                                      0));
}

/*
d_jit_ppc_emit_sld
  An X/XO-form word: opcode 31, extended opcode 27.
*/
int
d_jit_ppc_emit_sld(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      27,
                                      0));
}

/*
d_jit_ppc_emit_srd
  An X/XO-form word: opcode 31, extended opcode 539.
*/
int
d_jit_ppc_emit_srd(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      539,
                                      0));
}

/*
d_jit_ppc_emit_srad
  An X/XO-form word: opcode 31, extended opcode 794.
*/
int
d_jit_ppc_emit_srad(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      794,
                                      0));
}

/*
d_jit_ppc_emit_sradi
  The word ((uint32_t)31 << 26) | (((uint32_t)_rs & 0x1F) << 21) |
(((uint32_t)_ra & 0x1F) << 16) | ((_sh & 0x1Fu) << 11) | ((uint32_t)413 << 2) |
(((_sh >> 5) & 1u) << 1). -1 when _sh exceeds 63.
*/
int
d_jit_ppc_emit_sradi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh
)
{
    if (_sh > 63)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          ((uint32_t)31 << 26)
                          | (((uint32_t)_rs & 0x1F) << 21)
                          | (((uint32_t)_ra & 0x1F) << 16)
                          | ((_sh & 0x1Fu) << 11)
                          | ((uint32_t)413 << 2)
                          | (((_sh >> 5) & 1u) << 1));
}

/*
d_jit_ppc_emit_rldicl
  An MD-form word (opcode 30): extended opcode 0.
*/
int
d_jit_ppc_emit_rldicl(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mx
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_md(_rs,
                                       _ra,
                                       _sh,
                                       _mx,
                                       0,
                                       0));
}

/*
d_jit_ppc_emit_rldicr
  An MD-form word (opcode 30): extended opcode 1.
*/
int
d_jit_ppc_emit_rldicr(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mx
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_md(_rs,
                                       _ra,
                                       _sh,
                                       _mx,
                                       1,
                                       0));
}

/*
d_jit_ppc_emit_rldic
  An MD-form word (opcode 30): extended opcode 2.
*/
int
d_jit_ppc_emit_rldic(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mx
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_md(_rs,
                                       _ra,
                                       _sh,
                                       _mx,
                                       2,
                                       0));
}

/*
d_jit_ppc_emit_rldimi
  An MD-form word (opcode 30): extended opcode 3.
*/
int
d_jit_ppc_emit_rldimi(
    dj_jit_buffer* _buf,
    int            _ra,
    int            _rs,
    unsigned       _sh,
    unsigned       _mx
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_md(_rs,
                                       _ra,
                                       _sh,
                                       _mx,
                                       3,
                                       0));
}

/*
d_jit_ppc_emit_ld
  A DS-form word: opcode 58, extended opcode 0. -1 when _d is not a multiple of
4 or _d does not fit 16 signed bits.
*/
int
d_jit_ppc_emit_ld(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    if ( ((_d & 3) != 0) ||
         (!d_jit_ppc_fits_s16(_d)) )
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_ds(58,
                                       _rt,
                                       _ra,
                                       _d,
                                       0));
}

/*
d_jit_ppc_emit_ldu
  A DS-form word: opcode 58, extended opcode 1. -1 when _d is not a multiple of
4 or _d does not fit 16 signed bits.
*/
int
d_jit_ppc_emit_ldu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    if ( ((_d & 3) != 0) ||
         (!d_jit_ppc_fits_s16(_d)) )
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_ds(58,
                                       _rt,
                                       _ra,
                                       _d,
                                       1));
}

/*
d_jit_ppc_emit_lwa
  A DS-form word: opcode 58, extended opcode 2. -1 when _d is not a multiple of
4 or _d does not fit 16 signed bits.
*/
int
d_jit_ppc_emit_lwa(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int32_t        _d
)
{
    if ( ((_d & 3) != 0) ||
         (!d_jit_ppc_fits_s16(_d)) )
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_ds(58,
                                       _rt,
                                       _ra,
                                       _d,
                                       2));
}

/*
d_jit_ppc_emit_ldx
  An X/XO-form word: opcode 31, extended opcode 21.
*/
int
d_jit_ppc_emit_ldx(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rt,
                                      _ra,
                                      _rb,
                                      21,
                                      0));
}

/*
d_jit_ppc_emit_std
  A DS-form word: opcode 62, extended opcode 0. -1 when _d is not a multiple of
4 or _d does not fit 16 signed bits.
*/
int
d_jit_ppc_emit_std(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
)
{
    if ( ((_d & 3) != 0) ||
         (!d_jit_ppc_fits_s16(_d)) )
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_ds(62,
                                       _rs,
                                       _ra,
                                       _d,
                                       0));
}

/*
d_jit_ppc_emit_stdu
  A DS-form word: opcode 62, extended opcode 1. -1 when _d is not a multiple of
4 or _d does not fit 16 signed bits.
*/
int
d_jit_ppc_emit_stdu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int32_t        _d
)
{
    if ( ((_d & 3) != 0) ||
         (!d_jit_ppc_fits_s16(_d)) )
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_ppc_ds(62,
                                       _rs,
                                       _ra,
                                       _d,
                                       1));
}

/*
d_jit_ppc_emit_stdx
  An X/XO-form word: opcode 31, extended opcode 149.
*/
int
d_jit_ppc_emit_stdx(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _ra,
    int            _rb
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_ppc_x(31,
                                      _rs,
                                      _ra,
                                      _rb,
                                      149,
                                      0));
}


//==============================================================================
// 12. DIAGNOSTICS
//==============================================================================

/*
d_jit_ppc_reg_name
  The name from a table of the 32 general-purpose registers, indexed by the
number; "?" outside it.
*/
const char*
d_jit_ppc_reg_name(
    int _reg
)
{
    static const char* const names[32] = {
        "r0",  "r1",  "r2",  "r3",  "r4",  "r5",  "r6",  "r7",
        "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15",
        "r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23",
        "r24", "r25", "r26", "r27", "r28", "r29", "r30", "r31"
    };

    return ( (_reg >= 0) &&
             (_reg < 32) ) ? names[_reg] : "?";
}
