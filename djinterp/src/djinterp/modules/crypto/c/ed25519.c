/*******************************************************************************
* djinterp [crypto]                                                    ed25519.c
*
*   djinterp's own Ed25519 (ed25519.h), written from RFC 8032.
*   The field. An element of GF(2^255 - 19) is sixteen signed 64-bit limbs
* of 16 bits each, low limb first. Additions and subtractions leave limbs
* unreduced; a multiplication folds the top half back with 2^256 = 38 and
* carries twice, so every product's limbs are small again. The bounds that
* keep each product inside 64 bits hold because a multiplication's operands
* are always either carried, or one addition or subtraction of carried
* elements (|limb| < 2^18): then each of the 31 partial sums is below 2^41,
* and the fold below 2^47. Carrying divides by 2^16 with an arithmetic right
* shift, which every supported compiler gives for signed operands; a static
* assertion below holds the build to it.
*   The curve. Points are kept in extended coordinates (X:Y:Z:T), x = X/Z,
* y = Y/Z, xy = T/Z, with the unified addition of RFC 8032, 5.1.4, which is
* complete on this curve and so also doubles. A scalar multiplication is a
* Montgomery ladder over all 256 bits with constant-time swaps, so its time
* and memory accesses do not depend on the scalar.
*   The scalars. Reduction modulo the group's order L shifts the number in
* one bit at a time and subtracts L under a mask: 512 fixed steps, no branch
* on the value.
*   Every temporary that held a secret (the expanded key, the nonce, the
* ladder's points) is wiped before a function returns.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/ed25519.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/crypto/c/ed25519.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"  // d_crypto_wipe
#include "../../../../../inc/djinterp/modules/crypto/c/sha2.h"    // SHA-512
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t


D_STATIC_ASSERT( ((int64_t)-1 >> 1) == (int64_t)-1,
                 "ed25519.c carries with an arithmetic right shift");

// dj_internal_ed_fe
//   type: an element of GF(2^255 - 19), sixteen 16-bit limbs.
struct dj_internal_ed_fe
{
    int64_t v[16];
};

// dj_internal_ed_point
//   type: a point in extended coordinates.
struct dj_internal_ed_point
{
    struct dj_internal_ed_fe x;
    struct dj_internal_ed_fe y;
    struct dj_internal_ed_fe z;
    struct dj_internal_ed_fe t;
};

/*
D_INTERNAL_ED_D
  The curve's constant d = -121665/121666 mod p, little-endian.
*/
static const unsigned char D_INTERNAL_ED_D[32] =
{
    0xa3u, 0x78u, 0x59u, 0x13u, 0xcau, 0x4du, 0xebu, 0x75u,
    0xabu, 0xd8u, 0x41u, 0x41u, 0x4du, 0x0au, 0x70u, 0x00u,
    0x98u, 0xe8u, 0x79u, 0x77u, 0x79u, 0x40u, 0xc7u, 0x8cu,
    0x73u, 0xfeu, 0x6fu, 0x2bu, 0xeeu, 0x6cu, 0x03u, 0x52u
};

/*
D_INTERNAL_ED_SQRTM1
  A square root of -1 mod p, 2^((p - 1) / 4), little-endian.
*/
static const unsigned char D_INTERNAL_ED_SQRTM1[32] =
{
    0xb0u, 0xa0u, 0x0eu, 0x4au, 0x27u, 0x1bu, 0xeeu, 0xc4u,
    0x78u, 0xe4u, 0x2fu, 0xadu, 0x06u, 0x18u, 0x43u, 0x2fu,
    0xa7u, 0xd7u, 0xfbu, 0x3du, 0x99u, 0x00u, 0x4du, 0x2bu,
    0x0bu, 0xdfu, 0xc1u, 0x4fu, 0x80u, 0x24u, 0x83u, 0x2bu
};

/*
D_INTERNAL_ED_L
  The order of the base point,
L = 2^252 + 27742317777372353535851937790883648493, little-endian.
*/
static const unsigned char D_INTERNAL_ED_L[32] =
{
    0xedu, 0xd3u, 0xf5u, 0x5cu, 0x1au, 0x63u, 0x12u, 0x58u,
    0xd6u, 0x9cu, 0xf7u, 0xa2u, 0xdeu, 0xf9u, 0xdeu, 0x14u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x10u
};

/*
D_INTERNAL_ED_P
  The field's prime, p = 2^255 - 19, little-endian.
*/
static const unsigned char D_INTERNAL_ED_P[32] =
{
    0xedu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0x7fu
};

/*
D_INTERNAL_ED_BASE
  The base point B's encoding: y = 4/5 with x even (RFC 8032, 5.1).
*/
static const unsigned char D_INTERNAL_ED_BASE[32] =
{
    0x58u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u,
    0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u,
    0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u,
    0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u, 0x66u
};


//==============================================================================
// the field
//==============================================================================

/**
 * @brief Sets an element to a small non-negative number.
 *
 * @param[out] _o  the element.
 * @param[in]  _n  the number, below 2^16.
 */
static void
d_internal_ed_fe_small(
    struct dj_internal_ed_fe* _o,
    int64_t                   _n
)
{
    memset(_o, 0, sizeof(*_o));
    _o->v[0] = _n;

    return;
}

/**
 * @brief Reads 32 little-endian bytes as an element, the top bit dropped.
 *
 * @param[out] _o   the element.
 * @param[in]  _in  32 bytes.
 */
static void
d_internal_ed_fe_unpack(
    struct dj_internal_ed_fe* _o,
    const unsigned char*      _in
)
{
    unsigned i;

    for (i = 0; i < 16; ++i)
    {
        _o->v[i] = (int64_t)_in[2u * i] +
                   ((int64_t)_in[(2u * i) + 1u] << 8);
    }

    _o->v[15] &= 0x7FFF;

    return;
}

/**
 * @brief Carries every limb into the next, folding the top limb's carry
 *        into the bottom one as 38.
 *
 * @param[in,out] _o  the element.
 *
 * Each limb ends in [0, 2^16) as the pass leaves it; only limb 0 can take
 * more from the fold at the end, which the next pass carries.
 */
static void
d_internal_ed_fe_carry(
    struct dj_internal_ed_fe* _o
)
{
    unsigned i;

    for (i = 0; i < 16; ++i)
    {
        const int64_t c = _o->v[i] >> 16;

        _o->v[i] -= c * 65536;

        if (i < 15)
        {
            _o->v[i + 1u] += c;
        }
        else
        {
            _o->v[0] += 38 * c;
        }
    }

    return;
}

/**
 * @brief Adds two elements, unreduced.
 *
 * @param[out] _o  the sum; may be either operand.
 * @param[in]  _a  an operand.
 * @param[in]  _b  an operand.
 */
static void
d_internal_ed_fe_add(
    struct dj_internal_ed_fe*       _o,
    const struct dj_internal_ed_fe* _a,
    const struct dj_internal_ed_fe* _b
)
{
    unsigned i;

    for (i = 0; i < 16; ++i)
    {
        _o->v[i] = _a->v[i] + _b->v[i];
    }

    return;
}

/**
 * @brief Subtracts one element from another, unreduced.
 *
 * @param[out] _o  the difference; may be either operand.
 * @param[in]  _a  the element subtracted from.
 * @param[in]  _b  the element subtracted.
 */
static void
d_internal_ed_fe_sub(
    struct dj_internal_ed_fe*       _o,
    const struct dj_internal_ed_fe* _a,
    const struct dj_internal_ed_fe* _b
)
{
    unsigned i;

    for (i = 0; i < 16; ++i)
    {
        _o->v[i] = _a->v[i] - _b->v[i];
    }

    return;
}

/**
 * @brief Multiplies two elements, reduced and carried.
 *
 * @param[out] _o  the product; may be either operand.
 * @param[in]  _a  an operand, carried or one sum of carried elements.
 * @param[in]  _b  an operand, likewise.
 */
static void
d_internal_ed_fe_mul(
    struct dj_internal_ed_fe*       _o,
    const struct dj_internal_ed_fe* _a,
    const struct dj_internal_ed_fe* _b
)
{
    int64_t  t[31];
    unsigned i;
    unsigned j;

    memset(t, 0, sizeof(t));

    // the schoolbook product: 31 partial sums
    for (i = 0; i < 16; ++i)
    {
        for (j = 0; j < 16; ++j)
        {
            t[i + j] += _a->v[i] * _b->v[j];
        }
    }

    // fold limbs 16 to 30 back: 2^256 = 38 (mod p)
    for (i = 0; i < 15; ++i)
    {
        t[i] += 38 * t[i + 16u];
    }

    for (i = 0; i < 16; ++i)
    {
        _o->v[i] = t[i];
    }

    d_internal_ed_fe_carry(_o);
    d_internal_ed_fe_carry(_o);

    return;
}

/**
 * @brief Squares an element.
 *
 * @param[out] _o  the square; may be the operand.
 * @param[in]  _a  the operand.
 */
static void
d_internal_ed_fe_sq(
    struct dj_internal_ed_fe*       _o,
    const struct dj_internal_ed_fe* _a
)
{
    d_internal_ed_fe_mul(_o, _a, _a);

    return;
}

/**
 * @brief Inverts an element: a^(p - 2).
 *
 * @param[out] _o  the inverse (0 for 0); may be the operand.
 * @param[in]  _a  the operand.
 *
 * p - 2 = 2^255 - 21 is 255 one bits but for bits 4 and 2, so the ladder
 * squares at every bit and multiplies at every bit but those two.
 */
static void
d_internal_ed_fe_inv(
    struct dj_internal_ed_fe*       _o,
    const struct dj_internal_ed_fe* _a
)
{
    struct dj_internal_ed_fe c = *_a;
    int                      i;

    for (i = 253; i >= 0; --i)
    {
        d_internal_ed_fe_sq(&c, &c);

        if ( (i != 2) &&
             (i != 4) )
        {
            d_internal_ed_fe_mul(&c, &c, _a);
        }
    }

    *_o = c;

    return;
}

/**
 * @brief Raises an element to (p - 5) / 8 = 2^252 - 3, the step of a square
 *        root.
 *
 * @param[out] _o  the power; may be the operand.
 * @param[in]  _a  the operand.
 *
 * 2^252 - 3 is 252 one bits but for bit 1.
 */
static void
d_internal_ed_fe_pow2523(
    struct dj_internal_ed_fe*       _o,
    const struct dj_internal_ed_fe* _a
)
{
    struct dj_internal_ed_fe c = *_a;
    int                      i;

    for (i = 250; i >= 0; --i)
    {
        d_internal_ed_fe_sq(&c, &c);

        if (i != 1)
        {
            d_internal_ed_fe_mul(&c, &c, _a);
        }
    }

    *_o = c;

    return;
}

/**
 * @brief Writes an element in its canonical encoding, 32 bytes below p.
 *
 * @param[out] _out  32 bytes of room.
 * @param[in]  _a    the element, as a multiplication leaves it.
 *
 * Three carries leave every limb in [0, 2^16), so the value is below
 * 2^256 = 2p + 38; two subtractions of p, each kept only where it did not
 * borrow, bring it below p. The choice is a mask, not a branch.
 */
static void
d_internal_ed_fe_pack(
    unsigned char*                  _out,
    const struct dj_internal_ed_fe* _a
)
{
    struct dj_internal_ed_fe t = *_a;
    unsigned                 round;
    unsigned                 i;

    d_internal_ed_fe_carry(&t);
    d_internal_ed_fe_carry(&t);
    d_internal_ed_fe_carry(&t);

    for (round = 0; round < 2; ++round)
    {
        struct dj_internal_ed_fe m;
        int64_t                  borrow = 0;

        // m = t - p, limb by limb, with the borrow carried up
        for (i = 0; i < 16; ++i)
        {
            const int64_t limb = (i == 0)  ? 0xFFED :
                                 (i == 15) ? 0x7FFF :
                                             0xFFFF;

            m.v[i] = t.v[i] - limb - borrow;
            borrow = (m.v[i] >> 16) & 1;
            m.v[i] &= 0xFFFF;
        }

        // keep m where t - p did not borrow: t was at least p
        const int64_t keep = borrow - 1;

        for (i = 0; i < 16; ++i)
        {
            t.v[i] = (m.v[i] & keep) | (t.v[i] & ~keep);
        }
    }

    for (i = 0; i < 16; ++i)
    {
        _out[2u * i]        = (unsigned char)(t.v[i] & 0xFF);
        _out[(2u * i) + 1u] = (unsigned char)((t.v[i] >> 8) & 0xFF);
    }

    return;
}

/**
 * @brief Tells whether two elements are equal.
 *
 * @param[in] _a  an element.
 * @param[in] _b  an element.
 * @return 1 when their canonical encodings are equal, 0 otherwise.
 */
static int
d_internal_ed_fe_equal(
    const struct dj_internal_ed_fe* _a,
    const struct dj_internal_ed_fe* _b
)
{
    unsigned char a[32];
    unsigned char b[32];

    d_internal_ed_fe_pack(a, _a);
    d_internal_ed_fe_pack(b, _b);

    return d_crypto_equal(a, b, sizeof(a));
}

/**
 * @brief Gives an element's parity, its canonical encoding's low bit.
 *
 * @param[in] _a  the element.
 * @return 0 or 1.
 */
static int
d_internal_ed_fe_parity(
    const struct dj_internal_ed_fe* _a
)
{
    unsigned char a[32];

    d_internal_ed_fe_pack(a, _a);

    return (int)(a[0] & 1u);
}

/**
 * @brief Swaps two elements where a bit is 1, in constant time.
 *
 * @param[in,out] _p    an element.
 * @param[in,out] _q    an element.
 * @param[in]     _bit  0 or 1.
 */
static void
d_internal_ed_fe_swap(
    struct dj_internal_ed_fe* _p,
    struct dj_internal_ed_fe* _q,
    int64_t                   _bit
)
{
    const int64_t mask = -_bit;
    unsigned      i;

    for (i = 0; i < 16; ++i)
    {
        const int64_t t = mask & (_p->v[i] ^ _q->v[i]);

        _p->v[i] ^= t;
        _q->v[i] ^= t;
    }

    return;
}


//==============================================================================
// the curve
//==============================================================================

/**
 * @brief Sets a point to the neutral element, (0, 1).
 *
 * @param[out] _p  the point.
 */
static void
d_internal_ed_point_zero(
    struct dj_internal_ed_point* _p
)
{
    d_internal_ed_fe_small(&_p->x, 0);
    d_internal_ed_fe_small(&_p->y, 1);
    d_internal_ed_fe_small(&_p->z, 1);
    d_internal_ed_fe_small(&_p->t, 0);

    return;
}

/**
 * @brief Adds two points, or doubles one: RFC 8032, 5.1.4.
 *
 * @param[out] _o  the sum; may be either operand.
 * @param[in]  _p  a point.
 * @param[in]  _q  a point.
 */
static void
d_internal_ed_point_add(
    struct dj_internal_ed_point*       _o,
    const struct dj_internal_ed_point* _p,
    const struct dj_internal_ed_point* _q
)
{
    struct dj_internal_ed_fe d2;
    struct dj_internal_ed_fe a;
    struct dj_internal_ed_fe b;
    struct dj_internal_ed_fe c;
    struct dj_internal_ed_fe d;
    struct dj_internal_ed_fe t;
    struct dj_internal_ed_fe e;
    struct dj_internal_ed_fe f;
    struct dj_internal_ed_fe g;
    struct dj_internal_ed_fe h;

    // 2d
    d_internal_ed_fe_unpack(&d2, D_INTERNAL_ED_D);
    d_internal_ed_fe_add(&d2, &d2, &d2);
    d_internal_ed_fe_carry(&d2);

    // A = (Y1 - X1)(Y2 - X2), B = (Y1 + X1)(Y2 + X2)
    d_internal_ed_fe_sub(&a, &_p->y, &_p->x);
    d_internal_ed_fe_sub(&t, &_q->y, &_q->x);
    d_internal_ed_fe_mul(&a, &a, &t);
    d_internal_ed_fe_add(&b, &_p->y, &_p->x);
    d_internal_ed_fe_add(&t, &_q->y, &_q->x);
    d_internal_ed_fe_mul(&b, &b, &t);

    // C = T1 2d T2, D = 2 Z1 Z2
    d_internal_ed_fe_mul(&c, &_p->t, &_q->t);
    d_internal_ed_fe_mul(&c, &c, &d2);
    d_internal_ed_fe_mul(&d, &_p->z, &_q->z);
    d_internal_ed_fe_add(&d, &d, &d);

    // E = B - A, F = D - C, G = D + C, H = B + A
    d_internal_ed_fe_sub(&e, &b, &a);
    d_internal_ed_fe_sub(&f, &d, &c);
    d_internal_ed_fe_add(&g, &d, &c);
    d_internal_ed_fe_add(&h, &b, &a);

    // X3 = EF, Y3 = GH, T3 = EH, Z3 = FG
    d_internal_ed_fe_mul(&_o->x, &e, &f);
    d_internal_ed_fe_mul(&_o->y, &g, &h);
    d_internal_ed_fe_mul(&_o->t, &e, &h);
    d_internal_ed_fe_mul(&_o->z, &f, &g);

    return;
}

/**
 * @brief Swaps two points where a bit is 1, in constant time.
 *
 * @param[in,out] _p    a point.
 * @param[in,out] _q    a point.
 * @param[in]     _bit  0 or 1.
 */
static void
d_internal_ed_point_swap(
    struct dj_internal_ed_point* _p,
    struct dj_internal_ed_point* _q,
    int64_t                      _bit
)
{
    d_internal_ed_fe_swap(&_p->x, &_q->x, _bit);
    d_internal_ed_fe_swap(&_p->y, &_q->y, _bit);
    d_internal_ed_fe_swap(&_p->z, &_q->z, _bit);
    d_internal_ed_fe_swap(&_p->t, &_q->t, _bit);

    return;
}

/**
 * @brief Multiplies a point by a 256-bit scalar, in constant time.
 *
 * @param[out] _o       the product.
 * @param[in]  _p       the point.
 * @param[in]  _scalar  32 bytes, little-endian.
 *
 * A Montgomery ladder: r0 and r1 keep r1 - r0 = P. At each bit, from the
 * top, the pair is swapped where the bit is 1, r1 becomes r0 + r1 and r0
 * becomes 2 r0, and the swap is undone; every bit costs the same.
 */
static void
d_internal_ed_scalarmult(
    struct dj_internal_ed_point*       _o,
    const struct dj_internal_ed_point* _p,
    const unsigned char*               _scalar
)
{
    struct dj_internal_ed_point r0;
    struct dj_internal_ed_point r1 = *_p;
    int                         i;

    d_internal_ed_point_zero(&r0);

    for (i = 255; i >= 0; --i)
    {
        const int64_t bit = (int64_t)((_scalar[i >> 3] >> (i & 7)) & 1);

        d_internal_ed_point_swap(&r0, &r1, bit);
        d_internal_ed_point_add(&r1, &r0, &r1);
        d_internal_ed_point_add(&r0, &r0, &r0);
        d_internal_ed_point_swap(&r0, &r1, bit);
    }

    *_o = r0;
    d_crypto_wipe(&r0, sizeof(r0));
    d_crypto_wipe(&r1, sizeof(r1));

    return;
}

/**
 * @brief Writes a point's encoding: y, with x's parity in the top bit.
 *
 * @param[out] _out  32 bytes of room.
 * @param[in]  _p    the point.
 */
static void
d_internal_ed_point_pack(
    unsigned char*                     _out,
    const struct dj_internal_ed_point* _p
)
{
    struct dj_internal_ed_fe zi;
    struct dj_internal_ed_fe x;
    struct dj_internal_ed_fe y;

    d_internal_ed_fe_inv(&zi, &_p->z);
    d_internal_ed_fe_mul(&x, &_p->x, &zi);
    d_internal_ed_fe_mul(&y, &_p->y, &zi);
    d_internal_ed_fe_pack(_out, &y);
    _out[31] = (unsigned char)(_out[31] ^ (d_internal_ed_fe_parity(&x) << 7));

    return;
}

/**
 * @brief Tells whether 32 bytes, their top bit dropped, are below p.
 *
 * @param[in] _in  32 bytes.
 * @return 1 when they are, 0 when they are p or more.
 */
static int
d_internal_ed_canonical(
    const unsigned char* _in
)
{
    int i;

    for (i = 31; i >= 0; --i)
    {
        const unsigned byte = (i == 31) ? (_in[31] & 0x7Fu) : _in[i];

        if (byte != D_INTERNAL_ED_P[i])
        {
            return (byte < D_INTERNAL_ED_P[i]) ? 1 : 0;
        }
    }

    // equal to p
    return 0;
}

/**
 * @brief Reads a point's encoding: RFC 8032, 5.1.3.
 *
 * @param[out] _p   the point.
 * @param[in]  _in  32 bytes.
 * @return 1 for a canonical encoding of a point on the curve, 0 otherwise.
 *
 * x is recovered as u v^3 (u v^7)^((p - 5) / 8), with u = y^2 - 1 and
 * v = d y^2 + 1; where v x^2 is -u rather than u, x is multiplied by a
 * square root of -1, and where it is neither, y names no point. An x of 0
 * with the sign bit set is -0, the one non-canonical form with y below p.
 */
static int
d_internal_ed_point_unpack(
    struct dj_internal_ed_point* _p,
    const unsigned char*         _in
)
{
    struct dj_internal_ed_fe d;
    struct dj_internal_ed_fe one;
    struct dj_internal_ed_fe u;
    struct dj_internal_ed_fe v;
    struct dj_internal_ed_fe v3;
    struct dj_internal_ed_fe x;
    struct dj_internal_ed_fe check;
    struct dj_internal_ed_fe neg;
    struct dj_internal_ed_fe zero;
    const int                sign = (int)(_in[31] >> 7);

    if (!d_internal_ed_canonical(_in))
    {
        return 0;
    }

    d_internal_ed_fe_unpack(&d, D_INTERNAL_ED_D);
    d_internal_ed_fe_small(&one, 1);
    d_internal_ed_fe_small(&zero, 0);
    d_internal_ed_fe_unpack(&_p->y, _in);
    d_internal_ed_fe_small(&_p->z, 1);

    // u = y^2 - 1, v = d y^2 + 1
    d_internal_ed_fe_sq(&u, &_p->y);
    d_internal_ed_fe_mul(&v, &u, &d);
    d_internal_ed_fe_sub(&u, &u, &one);
    d_internal_ed_fe_carry(&u);
    d_internal_ed_fe_add(&v, &v, &one);
    d_internal_ed_fe_carry(&v);

    // x = u v^3 (u v^7)^((p - 5) / 8)
    d_internal_ed_fe_sq(&v3, &v);
    d_internal_ed_fe_mul(&v3, &v3, &v);
    d_internal_ed_fe_sq(&x, &v3);
    d_internal_ed_fe_mul(&x, &x, &v);
    d_internal_ed_fe_mul(&x, &x, &u);
    d_internal_ed_fe_pow2523(&x, &x);
    d_internal_ed_fe_mul(&x, &x, &v3);
    d_internal_ed_fe_mul(&x, &x, &u);

    // v x^2 is u, or -u (then x needs sqrt(-1)), or neither
    d_internal_ed_fe_sq(&check, &x);
    d_internal_ed_fe_mul(&check, &check, &v);
    d_internal_ed_fe_sub(&neg, &zero, &u);
    d_internal_ed_fe_carry(&neg);

    if (!d_internal_ed_fe_equal(&check, &u))
    {
        struct dj_internal_ed_fe root;

        if (!d_internal_ed_fe_equal(&check, &neg))
        {
            return 0;
        }

        d_internal_ed_fe_unpack(&root, D_INTERNAL_ED_SQRTM1);
        d_internal_ed_fe_mul(&x, &x, &root);
    }

    // -0 is not an encoding
    if ( (d_internal_ed_fe_equal(&x, &zero)) &&
         (sign == 1) )
    {
        return 0;
    }

    // take the root of the parity asked for
    if (d_internal_ed_fe_parity(&x) != sign)
    {
        d_internal_ed_fe_sub(&x, &zero, &x);
        d_internal_ed_fe_carry(&x);
    }

    _p->x = x;
    d_internal_ed_fe_mul(&_p->t, &_p->x, &_p->y);

    return 1;
}

/**
 * @brief Gives the base point B.
 *
 * @param[out] _b  the point.
 */
static void
d_internal_ed_base(
    struct dj_internal_ed_point* _b
)
{
    (void)d_internal_ed_point_unpack(_b, D_INTERNAL_ED_BASE);

    return;
}

/**
 * @brief Tells whether a point's order divides 8: [8]P is the neutral
 *        element.
 *
 * @param[in] _p  the point.
 * @return 1 for a point of small order, 0 otherwise.
 */
static int
d_internal_ed_small_order(
    const struct dj_internal_ed_point* _p
)
{
    struct dj_internal_ed_point q = *_p;
    struct dj_internal_ed_fe    zero;

    d_internal_ed_point_add(&q, &q, &q);
    d_internal_ed_point_add(&q, &q, &q);
    d_internal_ed_point_add(&q, &q, &q);
    d_internal_ed_fe_small(&zero, 0);

    return ( (d_internal_ed_fe_equal(&q.x, &zero)) &&
             (d_internal_ed_fe_equal(&q.y, &q.z)) ) ? 1 : 0;
}


//==============================================================================
// the scalars
//==============================================================================

/**
 * @brief Reduces a 512-bit little-endian number modulo L.
 *
 * @param[out] _out  32 bytes of room: the remainder, below L.
 * @param[in]  _in   64 bytes.
 *
 * The remainder r stays below L, so 2r + 1 is below 2^254 and fits its
 * eight words. Each of the 512 steps shifts one bit in and subtracts L,
 * keeping the difference only where it did not borrow.
 */
static void
d_internal_ed_sc_reduce(
    unsigned char*       _out,
    const unsigned char* _in
)
{
    uint32_t l[8];
    uint32_t r[8];
    unsigned i;
    int      bit;

    for (i = 0; i < 8; ++i)
    {
        l[i] = ( ((uint32_t)D_INTERNAL_ED_L[(4u * i)])             |
                 ((uint32_t)D_INTERNAL_ED_L[(4u * i) + 1u] << 8)   |
                 ((uint32_t)D_INTERNAL_ED_L[(4u * i) + 2u] << 16)  |
                 ((uint32_t)D_INTERNAL_ED_L[(4u * i) + 3u] << 24) );
        r[i] = 0;
    }

    for (bit = 511; bit >= 0; --bit)
    {
        uint32_t carry = (uint32_t)((_in[bit >> 3] >> (bit & 7)) & 1);
        uint32_t s[8];
        uint64_t borrow = 0;

        // r = 2r + bit
        for (i = 0; i < 8; ++i)
        {
            const uint32_t top = r[i] >> 31;

            r[i]  = (r[i] << 1) | carry;
            carry = top;
        }

        // s = r - L, and whether it borrowed
        for (i = 0; i < 8; ++i)
        {
            const uint64_t diff = (uint64_t)r[i] - l[i] - borrow;

            s[i]   = (uint32_t)(diff & 0xFFFFFFFFu);
            borrow = (diff >> 63) & 1u;
        }

        // keep s where r was at least L
        const uint32_t keep = (uint32_t)(borrow ^ 1u) * 0xFFFFFFFFu;

        for (i = 0; i < 8; ++i)
        {
            r[i] = (s[i] & keep) | (r[i] & ~keep);
        }
    }

    for (i = 0; i < 8; ++i)
    {
        _out[(4u * i)]      = (unsigned char)(r[i] & 0xFFu);
        _out[(4u * i) + 1u] = (unsigned char)((r[i] >> 8) & 0xFFu);
        _out[(4u * i) + 2u] = (unsigned char)((r[i] >> 16) & 0xFFu);
        _out[(4u * i) + 3u] = (unsigned char)((r[i] >> 24) & 0xFFu);
    }

    d_crypto_wipe(r, sizeof(r));

    return;
}

/**
 * @brief Computes (a b + c) mod L.
 *
 * @param[out] _out  32 bytes of room.
 * @param[in]  _a    32 bytes, little-endian.
 * @param[in]  _b    32 bytes, little-endian.
 * @param[in]  _c    32 bytes, little-endian.
 *
 * The product of two numbers below 2^256, plus a third, is below 2^512, so
 * the 64-byte sum is exact before it is reduced.
 */
static void
d_internal_ed_sc_muladd(
    unsigned char*       _out,
    const unsigned char* _a,
    const unsigned char* _b,
    const unsigned char* _c
)
{
    uint32_t      a[8];
    uint32_t      b[8];
    uint32_t      prod[16];
    unsigned char wide[64];
    uint64_t      carry;
    unsigned      i;
    unsigned      j;

    for (i = 0; i < 8; ++i)
    {
        a[i] = ( ((uint32_t)_a[(4u * i)])             |
                 ((uint32_t)_a[(4u * i) + 1u] << 8)   |
                 ((uint32_t)_a[(4u * i) + 2u] << 16)  |
                 ((uint32_t)_a[(4u * i) + 3u] << 24) );
        b[i] = ( ((uint32_t)_b[(4u * i)])             |
                 ((uint32_t)_b[(4u * i) + 1u] << 8)   |
                 ((uint32_t)_b[(4u * i) + 2u] << 16)  |
                 ((uint32_t)_b[(4u * i) + 3u] << 24) );
    }

    memset(prod, 0, sizeof(prod));

    // the schoolbook product, a row at a time
    for (i = 0; i < 8; ++i)
    {
        carry = 0;

        for (j = 0; j < 8; ++j)
        {
            const uint64_t t = ((uint64_t)a[i] * b[j]) + prod[i + j] + carry;

            prod[i + j] = (uint32_t)(t & 0xFFFFFFFFu);
            carry       = t >> 32;
        }

        prod[i + 8u] = (uint32_t)carry;
    }

    // add c
    carry = 0;

    for (i = 0; i < 16; ++i)
    {
        uint64_t t = (uint64_t)prod[i] + carry;

        if (i < 8)
        {
            t += ( ((uint64_t)_c[(4u * i)])             |
                   ((uint64_t)_c[(4u * i) + 1u] << 8)   |
                   ((uint64_t)_c[(4u * i) + 2u] << 16)  |
                   ((uint64_t)_c[(4u * i) + 3u] << 24) );
        }

        prod[i] = (uint32_t)(t & 0xFFFFFFFFu);
        carry   = t >> 32;
    }

    for (i = 0; i < 16; ++i)
    {
        wide[(4u * i)]      = (unsigned char)(prod[i] & 0xFFu);
        wide[(4u * i) + 1u] = (unsigned char)((prod[i] >> 8) & 0xFFu);
        wide[(4u * i) + 2u] = (unsigned char)((prod[i] >> 16) & 0xFFu);
        wide[(4u * i) + 3u] = (unsigned char)((prod[i] >> 24) & 0xFFu);
    }

    d_internal_ed_sc_reduce(_out, wide);
    d_crypto_wipe(a, sizeof(a));
    d_crypto_wipe(b, sizeof(b));
    d_crypto_wipe(prod, sizeof(prod));
    d_crypto_wipe(wide, sizeof(wide));

    return;
}

/**
 * @brief Expands a seed: its SHA-512, the first half clamped into the
 *        secret scalar a, the second half the prefix the nonce is made from.
 *
 * @param[out] _scalar  32 bytes of room: a.
 * @param[out] _prefix  32 bytes of room.
 * @param[in]  _seed    32 bytes.
 */
static void
d_internal_ed_expand(
    unsigned char*       _scalar,
    unsigned char*       _prefix,
    const unsigned char* _seed
)
{
    unsigned char h[64];

    d_crypto_sha512(_seed, 32, h);
    memcpy(_scalar, h, 32);
    memcpy(_prefix, h + 32, 32);
    _scalar[0]  = (unsigned char)(_scalar[0] & 248u);
    _scalar[31] = (unsigned char)((_scalar[31] & 127u) | 64u);
    d_crypto_wipe(h, sizeof(h));

    return;
}

/**
 * @brief Hashes R, A and the message, and reduces the hash modulo L: the
 *        challenge k of RFC 8032, 5.1.6 and 5.1.7.
 *
 * @param[out] _k        32 bytes of room.
 * @param[in]  _r        R's encoding, 32 bytes.
 * @param[in]  _a        A's encoding, 32 bytes.
 * @param[in]  _message  the message.
 * @param[in]  _size     its length.
 */
static void
d_internal_ed_challenge(
    unsigned char*       _k,
    const unsigned char* _r,
    const unsigned char* _a,
    const unsigned char* _message,
    size_t               _size
)
{
    struct dj_crypto_sha512 state;
    unsigned char           h[64];

    d_crypto_sha512_init(&state);
    d_crypto_sha512_update(&state, _r, 32);
    d_crypto_sha512_update(&state, _a, 32);
    d_crypto_sha512_update(&state, _message, _size);
    d_crypto_sha512_final(&state, h);
    d_internal_ed_sc_reduce(_k, h);

    return;
}

/*
d_crypto_ed25519_public
  A = [a]B, with a the clamped first half of the seed's SHA-512.
*/
int
d_crypto_ed25519_public(
    const unsigned char* _seed,
    unsigned char*       _public_key
)
{
    if ( (!_seed) ||
         (!_public_key) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    struct dj_internal_ed_point base;
    struct dj_internal_ed_point point;
    unsigned char               scalar[32];
    unsigned char               prefix[32];

    d_internal_ed_expand(scalar, prefix, _seed);
    d_internal_ed_base(&base);
    d_internal_ed_scalarmult(&point, &base, scalar);
    d_internal_ed_point_pack(_public_key, &point);
    d_crypto_wipe(scalar, sizeof(scalar));
    d_crypto_wipe(prefix, sizeof(prefix));
    d_crypto_wipe(&point, sizeof(point));

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_ed25519_sign
  RFC 8032, 5.1.6: the nonce r is the prefix and message hashed, reduced; R
is [r]B; S is r + k a modulo L, with k the challenge over R, A and the
message. The message is read twice, once for r and once for k.
*/
int
d_crypto_ed25519_sign(
    const unsigned char* _seed,
    const unsigned char* _message,
    size_t               _size,
    unsigned char*       _signature
)
{
    if ( (!_seed)       ||
         (!_signature)  ||
         ( (!_message) &&
           (_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    struct dj_internal_ed_point base;
    struct dj_internal_ed_point point;
    struct dj_crypto_sha512     state;
    unsigned char               scalar[32];
    unsigned char               prefix[32];
    unsigned char               public_key[32];
    unsigned char               h[64];
    unsigned char               r[32];
    unsigned char               k[32];

    d_internal_ed_expand(scalar, prefix, _seed);
    d_internal_ed_base(&base);

    // A
    d_internal_ed_scalarmult(&point, &base, scalar);
    d_internal_ed_point_pack(public_key, &point);

    // r = SHA-512(prefix || M) mod L, R = [r]B
    d_crypto_sha512_init(&state);
    d_crypto_sha512_update(&state, prefix, 32);
    d_crypto_sha512_update(&state, _message, _size);
    d_crypto_sha512_final(&state, h);
    d_internal_ed_sc_reduce(r, h);
    d_internal_ed_scalarmult(&point, &base, r);
    d_internal_ed_point_pack(_signature, &point);

    // S = (r + k a) mod L
    d_internal_ed_challenge(k, _signature, public_key, _message, _size);
    d_internal_ed_sc_muladd(_signature + 32, k, scalar, r);

    d_crypto_wipe(scalar, sizeof(scalar));
    d_crypto_wipe(prefix, sizeof(prefix));
    d_crypto_wipe(h, sizeof(h));
    d_crypto_wipe(r, sizeof(r));
    d_crypto_wipe(&point, sizeof(point));

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_ed25519_check_signature
  S, the signature's second half, is compared with L from its top byte down.
*/
int
d_crypto_ed25519_check_signature(
    const unsigned char* _signature
)
{
    if (!_signature)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    const unsigned char* s = _signature + 32;
    int                  i;

    for (i = 31; i >= 0; --i)
    {
        if (s[i] != D_INTERNAL_ED_L[i])
        {
            return (s[i] < D_INTERNAL_ED_L[i]) ? D_CRYPTO_STATUS_OK
                                               : D_CRYPTO_STATUS_BAD_SIGNATURE;
        }
    }

    // S = L
    return D_CRYPTO_STATUS_BAD_SIGNATURE;
}

/*
d_crypto_ed25519_check_public
  The encoding must decode canonically, and the point must not be one of
the eight whose order divides 8.
*/
int
d_crypto_ed25519_check_public(
    const unsigned char* _public_key
)
{
    if (!_public_key)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    struct dj_internal_ed_point a;

    if ( (!d_internal_ed_point_unpack(&a, _public_key)) ||
         (d_internal_ed_small_order(&a)) )
    {
        return D_CRYPTO_STATUS_BAD_KEY;
    }

    return D_CRYPTO_STATUS_OK;
}

/*
d_crypto_ed25519_verify
  RFC 8032, 5.1.7, without the cofactor: [S]B - [k]A is computed and
encoded, and its encoding compared with R's bytes. An R whose encoding is
not canonical can never equal an encoding this code writes, so it is
refused without being decoded.
*/
int
d_crypto_ed25519_verify(
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
)
{
    if ( (!_public_key)  ||
         (!_signature)   ||
         ( (!_message) &&
           (_size > 0) ) )
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    if (d_crypto_ed25519_check_signature(_signature) != D_CRYPTO_STATUS_OK)
    {
        return D_CRYPTO_STATUS_BAD_SIGNATURE;
    }

    struct dj_internal_ed_point a;
    struct dj_internal_ed_point base;
    struct dj_internal_ed_point sb;
    struct dj_internal_ed_point ka;
    struct dj_internal_ed_fe    zero;
    unsigned char               k[32];
    unsigned char               check[32];

    if ( (!d_internal_ed_point_unpack(&a, _public_key)) ||
         (d_internal_ed_small_order(&a)) )
    {
        return D_CRYPTO_STATUS_BAD_KEY;
    }

    // -A
    d_internal_ed_fe_small(&zero, 0);
    d_internal_ed_fe_sub(&a.x, &zero, &a.x);
    d_internal_ed_fe_carry(&a.x);
    d_internal_ed_fe_sub(&a.t, &zero, &a.t);
    d_internal_ed_fe_carry(&a.t);

    // [S]B + [k](-A)
    d_internal_ed_challenge(k, _signature, _public_key, _message, _size);
    d_internal_ed_base(&base);
    d_internal_ed_scalarmult(&sb, &base, _signature + 32);
    d_internal_ed_scalarmult(&ka, &a, k);
    d_internal_ed_point_add(&sb, &sb, &ka);
    d_internal_ed_point_pack(check, &sb);

    return d_crypto_equal(check, _signature, 32)
               ? D_CRYPTO_STATUS_OK
               : D_CRYPTO_STATUS_BAD_SIGNATURE;
}
