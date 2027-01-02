"""gen_c_math.quaternion_text - the text of quaternion.h's shared kernels.

One module of scripts/gen_c_math_float.py, which runs them all; see it."""


# -----------------------------------------------------------------------------
# quaternion_kernels.h
# -----------------------------------------------------------------------------
# The kernels, once, in long double, for the three families: the algebra on
# exact products and pairs, what of it double takes in its own (section 1.3),
# the rotations, the roots, and what the pure bodies of exp, log, sqrt, pow and
# slerp call (S811, S812). Section 1.8, their functions in 256 bits, is
# quaternion_big.py's (S818).

QUAT_KERNELS_PURE = r"""

//==============================================================================
// 1.  THE KERNELS
//==============================================================================
// In long double, for the long double family, and by the same text in double,
// for float and double where the target evaluates double in double
// (math_common.h, section 4.3; S833): sections 1.9 to 1.14. A family's values
// are values of that type exactly, and a part of its result is the kernel's,
// a pair and a power of 2, rounded once (complex_number.h's section 3.1).
// Sums that cancel are carried as pairs (elementary.h's section 1.1), each
// product of two parts exact by Dekker's, so that a part's error is some
// 2^-2P of its terms, P that type's precision, and what takes an elementary
// function is good to some 2^-(P + 24). Each kernel says how far off its
// parts may be, or has them all as near as the algebra's; a family rounds a
// part once where that tells which of two values is the nearer, and otherwise
// works it out again in 256 bits (section 1.8, S818), so that every part is
// the exact one rounded once, the same bits whatever long double is. Operands
// are scaled by powers of 2 to a largest part in [1, 2) where Dekker's
// products could overflow or lose their low parts.


// 1.1    Pairs and scaling
//------------------------------------------------------------------------------

// d_internal_quaternion_finite_ldbl
//   whether each of _v's _n parts is finite.
D_MATH_FN_KERNEL bool
d_internal_quaternion_finite_ldbl(
    const long double* _v,
    size_t             _n
)
{
    size_t i = 0u;

    // a NaN or an infinity among the parts
    for (i = 0u; i < _n; ++i)
    {
        if ( (_v[i] != _v[i]) ||
             (d_internal_complex_is_inf_ldbl(_v[i])) )
        {
            return false;
        }
    }

    return true;
}

// d_internal_quaternion_has_nan_ldbl
//   whether any of _v's _n parts is a NaN.
D_MATH_FN_KERNEL bool
d_internal_quaternion_has_nan_ldbl(
    const long double* _v,
    size_t             _n
)
{
    size_t i = 0u;

    // a NaN among the parts
    for (i = 0u; i < _n; ++i)
    {
        if (_v[i] != _v[i])
        {
            return true;
        }
    }

    return false;
}

// d_internal_quaternion_has_inf_ldbl
//   whether any of _v's _n parts is an infinity.
D_MATH_FN_KERNEL bool
d_internal_quaternion_has_inf_ldbl(
    const long double* _v,
    size_t             _n
)
{
    size_t i = 0u;

    // an infinity among the parts
    for (i = 0u; i < _n; ++i)
    {
        if (d_internal_complex_is_inf_ldbl(_v[i]))
        {
            return true;
        }
    }

    return false;
}

// d_internal_quaternion_is_zero_ldbl
//   whether each of _v's _n parts is 0, of either sign.
D_MATH_FN_KERNEL bool
d_internal_quaternion_is_zero_ldbl(
    const long double* _v,
    size_t             _n
)
{
    size_t i = 0u;

    // a part that is not 0
    for (i = 0u; i < _n; ++i)
    {
        if (_v[i] != 0.0L)
        {
            return false;
        }
    }

    return true;
}

// d_internal_quaternion_safe_ldbl
//   whether each of _v's _n parts is 0 or lies where Dekker's products of two
// such parts neither overflow nor lose their low parts in any long double
// (complex_number.h's d_internal_complex_safe_dbl).
D_MATH_FN_KERNEL bool
d_internal_quaternion_safe_ldbl(
    const long double* _v,
    size_t             _n
)
{
    size_t i = 0u;

    // a part outside the range
    for (i = 0u; i < _n; ++i)
    {
        const long double a = d_internal_complex_abs_ldbl(_v[i]);

        if ( (a != 0.0L) &&
             ( (a < 1e-137L) ||
               (a > 1e138L) ) )
        {
            return false;
        }
    }

    return true;
}

// d_internal_quaternion_is_plain_ldbl
//   whether each of _v's _n parts is 0 or plain (complex_number.h's is_plain).
D_MATH_FN_KERNEL bool
d_internal_quaternion_is_plain_ldbl(
    const long double* _v,
    size_t             _n
)
{
    size_t i = 0u;

    for (i = 0u; i < _n; ++i)
    {
        if ( (_v[i] != 0.0L) &&
             (!d_internal_complex_is_plain_ldbl(_v[i])) )
        {
            return false;
        }
    }

    return true;
}

// d_internal_quaternion_exponent_ldbl
//   the binade of the largest magnitude among _v's _n parts, each finite and
// one not 0.
D_MATH_FN_KERNEL int
d_internal_quaternion_exponent_ldbl(
    const long double* _v,
    size_t             _n
)
{
    long double largest = 0.0L;
    size_t      i       = 0u;

    // the largest magnitude
    for (i = 0u; i < _n; ++i)
    {
        const long double a = d_internal_complex_abs_ldbl(_v[i]);

        if (a > largest)
        {
            largest = a;
        }
    }

    return d_internal_complex_exponent_ldbl(largest);
}

// d_internal_quaternion_scale_all_ldbl
//   _out = each of _v's _n parts times 2^_k, each rounded once: exact but
// where it falls into the subnormals, 2^-2P and more below the largest part
// once that is in [1, 2). _out may be _v.
D_MATH_FN_KERNEL void
d_internal_quaternion_scale_all_ldbl(
    long double*       _out,
    const long double* _v,
    size_t             _n,
    int                _k
)
{
    size_t i = 0u;

    // each part by the power
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = d_internal_complex_scale_ldbl(_v[i], _k);
    }

    return;
}

// d_internal_quaternion_fill_nan_ldbl
//   _out = _n parts, each a NaN.
D_MATH_FN_KERNEL void
d_internal_quaternion_fill_nan_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    size_t                                _n
)
{
    size_t i = 0u;

    // every part a NaN
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = d_internal_complex_part_exact_ldbl(
            d_internal_math_nan_ldbl());
    }

    return;
}

// d_internal_quaternion_direction_ldbl
//   _out = the direction of _v's _n parts, 4 at most and at least one infinite:
// each infinite part +-1 / sqrt(their count), a pair, the rest 0 of their own
// signs - the limit of v / |v| as the finite parts are left behind.
D_MATH_FN_KERNEL void
d_internal_quaternion_direction_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _v,
    size_t                                _n
)
{
    const struct dj_internal_math_pair_ldbl one =
        d_internal_math_pair_of_ldbl(1.0L, 0.0L);
    long double count = 0.0L;
    size_t      i     = 0u;

    // the infinite parts' count
    for (i = 0u; i < _n; ++i)
    {
        if (d_internal_complex_is_inf_ldbl(_v[i]))
        {
            count += 1.0L;
        }
    }

    {
        // 1 / sqrt(count), exact for 1 and 4
        const struct dj_internal_math_pair_ldbl unit =
            d_internal_math_pair_quotient_ldbl(
                one, d_internal_math_sqrt_pair_from_ldbl(
                         d_internal_math_pair_of_ldbl(count, 0.0L),
                         d_math_sqrt_c_ldbl(count)));

        // each part along the infinities
        for (i = 0u; i < _n; ++i)
        {
            _out[i] = d_internal_complex_part_signed_ldbl(
                d_internal_complex_is_inf_ldbl(_v[i])
                    ? d_internal_complex_part_of_ldbl(unit, 0)
                    : d_internal_complex_part_exact_ldbl(0.0L), _v[i]);
        }
    }

    return;
}

// d_internal_quaternion_along_ldbl
//   _u _s, where _u is 0 a zero, its sign _u's times _s's: a part of a vector
// that is 0 stays 0, whatever the value it is taken along - an infinity or a
// NaN among them - as an exact 0 times anything is 0.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_along_ldbl(
    struct dj_internal_complex_part_ldbl _u,
    struct dj_internal_complex_part_ldbl _s
)
{
    const long double u = _u.value.high;
    const long double t = _s.value.high;

    // a zero part: a zero, of the product's sign
    if (u == 0.0L)
    {
        const long double zero = d_internal_complex_copysign_ldbl(0.0L, t);

        return d_internal_complex_part_exact_ldbl(
            d_internal_math_negative_ldbl(u) ? -zero : zero);
    }

    // an infinity or a NaN: the product's
    if ( (t != t) ||
         (d_internal_complex_is_inf_ldbl(t)) )
    {
        return d_internal_complex_part_exact_ldbl(u * t);
    }

    return d_internal_complex_part_product_ldbl(_u, _s);
}

// d_internal_quaternion_smallest_ldbl
//   the index of the smallest in magnitude of _v's three parts, the first among
// equals.
D_MATH_FN_KERNEL size_t
d_internal_quaternion_smallest_ldbl(
    const long double* _v
)
{
    const long double x = d_internal_complex_abs_ldbl(_v[0]);
    const long double y = d_internal_complex_abs_ldbl(_v[1]);
    const long double z = d_internal_complex_abs_ldbl(_v[2]);

    if ( (x <= y) &&
         (x <= z) )
    {
        return 0u;
    }

    return (y <= z) ? 1u
                    : 2u;
}

// d_internal_quaternion_spare_ldbl
//   2^-26: what a part of the algebra, some 2^-(2P - 24) of itself off, may be
// off by, in units of 2^-(P + 1) of itself, 53 bits being the fewest P is.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_quaternion_spare_ldbl(void)
{
    return 0.00000001490116119384765625L;
}

// d_internal_quaternion_binade_ldbl
//   _p's binade, its power of 2 and all; -2^20, below every other, for a zero.
D_MATH_FN_KERNEL int
d_internal_quaternion_binade_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    return (_p.value.high == 0.0L)
               ? -1048576
               : (_p.exponent + d_internal_complex_exponent_ldbl(_p.value.high));
}

// d_internal_quaternion_power_ldbl
//   2^_k, 2^1000 for more and 0 for less than 2^-1000.
D_MATH_FN_KERNEL long double
d_internal_quaternion_power_ldbl(
    int _k
)
{
    return (_k < -1000) ? 0.0L
                        : d_internal_math_pow2_ldbl((_k > 1000) ? 1000 : _k);
}

// d_internal_quaternion_magnitude_ldbl
//   |_p| or up to twice it, 2^1000 at most and 0 for less than 2^-1000.
D_MATH_FN_KERNEL long double
d_internal_quaternion_magnitude_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    return ( (_p.exponent == 0) &&
             (d_internal_complex_is_plain_ldbl(_p.value.high)) )
               ? d_internal_complex_abs_ldbl(_p.value.high)
               : d_internal_quaternion_power_ldbl(
                     d_internal_quaternion_binade_ldbl(_p) + 1);
}

// d_internal_quaternion_ratio_ldbl
//   |_a| / |_b| or up to 4 times it, 2^1000 at most, as where _b is 0; 0 where _a
// is.
D_MATH_FN_KERNEL long double
d_internal_quaternion_ratio_ldbl(
    struct dj_internal_complex_part_ldbl _a,
    struct dj_internal_complex_part_ldbl _b
)
{
    if (_a.value.high == 0.0L)
    {
        return 0.0L;
    }

    // plain, at one power of 2
    if ( (_a.exponent == _b.exponent)                      &&
         (d_internal_complex_is_plain_ldbl(_a.value.high)) &&
         (d_internal_complex_is_plain_ldbl(_b.value.high)) )
    {
        return d_internal_complex_abs_ldbl(_a.value.high / _b.value.high);
    }

    return d_internal_quaternion_power_ldbl(
        (d_internal_quaternion_binade_ldbl(_a) + 1) -
        d_internal_quaternion_binade_ldbl(_b));
}

// d_internal_quaternion_both_ldbl
//   |_a| + |_b| or up to 4 times it, as a part's high value.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_both_ldbl(
    struct dj_internal_complex_part_ldbl _a,
    struct dj_internal_complex_part_ldbl _b
)
{
    const long double a = d_internal_complex_abs_ldbl(_a.value.high);
    const long double b = d_internal_complex_abs_ldbl(_b.value.high);

    if ( (_a.exponent == _b.exponent) ||
         (a == 0.0L)                  ||
         (b == 0.0L) )
    {
        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_of_ldbl(a + b, 0.0L),
            (a == 0.0L) ? _b.exponent : _a.exponent);
    }

    {
        const int ea = d_internal_quaternion_binade_ldbl(_a);
        const int eb = d_internal_quaternion_binade_ldbl(_b);

        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_of_ldbl(1.0L, 0.0L),
            ((ea > eb) ? ea : eb) + 2);
    }
}

// d_internal_quaternion_larger_ldbl
//   the larger in magnitude of _a and _b, or either where they are within twice
// one another.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_larger_ldbl(
    struct dj_internal_complex_part_ldbl _a,
    struct dj_internal_complex_part_ldbl _b
)
{
    const long double a = d_internal_complex_abs_ldbl(_a.value.high);
    const long double b = d_internal_complex_abs_ldbl(_b.value.high);

    if ( (_a.exponent == _b.exponent) ||
         (a == 0.0L)                  ||
         (b == 0.0L) )
    {
        return (a > b) ? _a : _b;
    }

    return (d_internal_quaternion_binade_ldbl(_a) >
            d_internal_quaternion_binade_ldbl(_b)) ? _a : _b;
}

// d_internal_quaternion_dot_exact_ldbl
//   the sum of the _n products _a[i] _b[i], 4 at most, as a pair: the exact sum
// rounded once, and what that leaves, rounded (exact_arithmetic.h's expansions).
D_MATH_FN_COLD struct dj_internal_math_pair_ldbl
d_internal_quaternion_dot_exact_ldbl(
    const long double* _a,
    const long double* _b,
    size_t             _n
)
{
    struct dj_internal_math_expansion_ldbl e = { { 0.0L }, 0 };
    size_t i = 0u;

    for (i = 0u; i < _n; ++i)
    {
        const struct dj_internal_math_pair_ldbl p =
            d_internal_math_product_exact_ldbl(_a[i], _b[i]);

        e = d_internal_math_expansion_grow_ldbl(e, p.low);
        e = d_internal_math_expansion_grow_ldbl(e, p.high);
    }

    return d_internal_math_expansion_rounded_ldbl(e);
}

// d_internal_quaternion_dot_ldbl
//   the sum of the _n products _a[i] _b[i], in order, as a pair: each product
// exact (Dekker's, its factors safe or scaled), the high parts summed by
// two-sums, the low parts and the two-sums' errors after, and the pair
// renormalized - Ogita, Rump and Oishi's Dot2, as accurate as the sum
// computed in twice the precision and rounded once; where it has lost more than
// sixteen bits of its terms, all of them exactly (dot_exact, above), but not with
// D_CFG_MATH_LAST_PHASE at never, so that the pair is within 2^-(2P - 20) of the
// sum and 0 only where that is. A sum of 0 is +0, as IEEE's arithmetic makes an
// exact sum of terms not all 0; where every product is 0, their sum in order, -0
// where each is -0.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_quaternion_dot_ldbl(
    const long double* _a,
    const long double* _b,
    size_t             _n
)
{
    struct dj_internal_math_pair_ldbl result = { 0.0L, 0.0L };
    long double                     high   = 0.0L;
    long double                     rest   = 0.0L;
    long double                     size   = 0.0L;
    long double                     zeros  = 0.0L;
    bool                            zero   = true;
    size_t                          i      = 0u;

    // each product exactly, its high part into the running sum
    for (i = 0u; i < _n; ++i)
    {
        const struct dj_internal_math_pair_ldbl p =
            d_internal_math_product_exact_ldbl(_a[i], _b[i]);
        const struct dj_internal_math_pair_ldbl s =
            d_internal_math_two_sum_ldbl(high, p.high);
        const long double term = _a[i] * _b[i];

        high  = s.high;
        rest  = rest + (s.low + p.low);
        size  = size + d_internal_complex_abs_ldbl(p.high);
        zero  = ( (zero) &&
                  (term == 0.0L) );
        zeros = (i == 0u) ? term : (zeros + term);
    }

    result = d_internal_math_two_sum_ldbl(high, rest);

    if ( (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER) &&
         (d_internal_complex_abs_ldbl(result.high) < (size * 0.0000152587890625L)) )
    {
        result = d_internal_quaternion_dot_exact_ldbl(_a, _b, _n);
    }

    // an exact zero: +0, or the zero products' own sum
    if (result.high == 0.0L)
    {
        result.high = zero ? zeros : 0.0L;
        result.low  = 0.0L;
    }

    return result;
}

// d_internal_quaternion_over_ldbl
//   _u / _n 2^_k as a part, _n.high positive and plain, or a sum of squares of
// safe values (d_internal_quaternion_safe_ldbl): a u that is not plain
// (complex_number.h's is_plain) taken to its own binade first, so that
// Dekker's product of the quotient and n is exact, and the quotient good to
// some 2^-2P of it. A zero is the division's, of its sign.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_over_ldbl(
    struct dj_internal_math_pair_ldbl _u,
    struct dj_internal_math_pair_ldbl _n,
    int                               _k
)
{
    // a zero: its sign kept
    if (_u.high == 0.0L)
    {
        return d_internal_complex_part_exact_ldbl(_u.high / _n.high);
    }

    // nothing to scale
    if (d_internal_complex_is_plain_ldbl(_u.high))
    {
        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_quotient_ldbl(_u, _n), _k);
    }

    {
        const int e = d_internal_complex_exponent_ldbl(_u.high);

        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_quotient_ldbl(
                d_internal_complex_pair_shifted_ldbl(_u, -e), _n), e + _k);
    }
}

// d_internal_quaternion_sum_ldbl
//   _a + _b, parts, as a part: both at the greater's own binade.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_sum_ldbl(
    struct dj_internal_complex_part_ldbl _a,
    struct dj_internal_complex_part_ldbl _b
)
{
    // a zero: the other, or the two zeros' sum
    if (_a.value.high == 0.0L)
    {
        return (_b.value.high == 0.0L)
                   ? d_internal_complex_part_exact_ldbl(_a.value.high +
                                                        _b.value.high)
                   : _b;
    }

    if (_b.value.high == 0.0L)
    {
        return _a;
    }

    // both plain, at one power of 2
    if ( (_a.exponent == _b.exponent)                   &&
         (d_internal_complex_is_plain_ldbl(_a.value.high)) &&
         (d_internal_complex_is_plain_ldbl(_b.value.high)) )
    {
        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_sum_ldbl(_a.value, _b.value), _a.exponent);
    }

    {
        const int ea = _a.exponent +
                       d_internal_complex_exponent_ldbl(_a.value.high);
        const int eb = _b.exponent +
                       d_internal_complex_exponent_ldbl(_b.value.high);
        const int e  = (ea > eb) ? ea : eb;

        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_sum_ldbl(
                d_internal_complex_pair_shifted_ldbl(_a.value,
                                                     _a.exponent - e),
                d_internal_complex_pair_shifted_ldbl(_b.value,
                                                     _b.exponent - e)), e);
    }
}

// d_internal_quaternion_even_ldbl
//   _p, positive and with an even exponent, written again with its value from
// 1 to 4 and an even exponent still: its root's exponent is then half of it.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_even_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    const int e    = d_internal_complex_exponent_ldbl(_p.value.high);
    const int even = e - (((e % 2) + 2) % 2);

    return d_internal_complex_part_of_ldbl(
        d_internal_complex_pair_shifted_ldbl(_p.value, -even),
        _p.exponent + even);
}

// d_internal_quaternion_own_ldbl
//   _p written again with its value at its own binade, from 1 to 2, so that its
// products stay in every long double's range; a plain value and a zero as they
// are.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_own_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    int e = 0;

    if ( (_p.value.high == 0.0L) ||
         (d_internal_complex_is_plain_ldbl(_p.value.high)) )
    {
        return _p;
    }

    e = d_internal_complex_exponent_ldbl(_p.value.high);

    return d_internal_complex_part_of_ldbl(
        d_internal_complex_pair_shifted_ldbl(_p.value, -e), _p.exponent + e);
}

// d_internal_quaternion_lerp_ldbl
//   (1 - _t) _a + _t _b as a part: 1 - t exactly as a pair, each product a
// pair, their sum a pair - exact at t = 0 and t = 1; and in *_size the sum of the
// products' magnitudes, or up to 4 times it: the measure of what theirs may be
// off by.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_lerp_ldbl(
    struct dj_internal_complex_part_ldbl* _size,
    long double                           _a,
    long double                           _b,
    long double                           _t
)
{
    const struct dj_internal_math_pair_ldbl rest =
        d_internal_math_two_sum_ldbl(1.0L, -_t);
    const int e = (d_internal_complex_abs_ldbl(_t) > 1.0L)
                      ? d_internal_complex_exponent_ldbl(_t) : 0;
    const struct dj_internal_complex_part_ldbl p =
        d_internal_complex_part_product_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_complex_pair_shifted_ldbl(rest, -e), e),
            d_internal_complex_part_scaled_ldbl(_a));
    const struct dj_internal_complex_part_ldbl q =
        d_internal_complex_part_product_ldbl(
            d_internal_complex_part_scaled_ldbl(_t),
            d_internal_complex_part_scaled_ldbl(_b));

    *_size = d_internal_quaternion_both_ldbl(p, q);

    return d_internal_quaternion_sum_ldbl(p, q);
}


// 1.2    The algebra
//------------------------------------------------------------------------------
// Hamilton's product and the quotients, each part a sum of four products as
// d_internal_quaternion_dot_ldbl sums them, for finite operands; the families take
// the formulas as written where a part is infinite or a NaN.

// d_internal_quaternion_dot_far_ldbl
//   the sum of the _n products _a[i] _b[i], at most 4, as a part, however far
// apart they lie: exactly, in 256 bits (precision/big_functions.h).
D_MATH_FN_COLD struct dj_internal_complex_part_ldbl
d_internal_quaternion_dot_far_ldbl(
    const long double* _a,
    const long double* _b,
    size_t             _n
)
{
    struct dj_internal_math_big_terms_dbl sum =
        d_internal_math_big_no_terms_dbl();
    size_t i = 0u;

    for (i = 0u; i < _n; ++i)
    {
        d_internal_math_big_put_dbl(
            &sum, d_internal_math_big_mul_dbl(
                      d_internal_math_big_of_ldbl(_a[i]),
                      d_internal_math_big_of_ldbl(_b[i])));
    }

    {
        const struct dj_internal_math_big_pair_ldbl w =
            d_internal_math_big_to_pair_ldbl(d_internal_math_big_total_dbl(sum));

        return d_internal_complex_part_of_ldbl(w.value, w.exponent);
    }
}

// d_internal_quaternion_dot_apart_ldbl
//   d_internal_quaternion_dot_ldbl's sum of _n products, at most 4, as a part,
// whatever the finite factors' sizes (S812): each factor at its own binade, so
// that a small one beside a large keeps its bits, and each product as far
// below the greatest as it lies, or 2^(EMIN/2) of it, where its sign alone can
// count; where the others cancel and it is what is left, all of them again in
// 256 bits (dot_far, above).
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_dot_apart_ldbl(
    const long double* _a,
    const long double* _b,
    size_t             _n
)
{
    long double a[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    long double b[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    int         e[4] = { 0, 0, 0, 0 };
    int         top  = 0;
    bool        any  = false;
    bool        nearer = false;
    size_t      i    = 0u;

    // each product's binades, and the greatest's
    for (i = 0u; i < _n; ++i)
    {
        // a zero as it is, of its sign
        if ( (_a[i] == 0.0L) ||
             (_b[i] == 0.0L) )
        {
            a[i] = _a[i] * _b[i];
            b[i] = 1.0L;

            continue;
        }

        {
            const int ea = d_internal_complex_exponent_ldbl(_a[i]);
            const int eb = d_internal_complex_exponent_ldbl(_b[i]);

            a[i] = d_internal_complex_scale_ldbl(_a[i], -ea);
            b[i] = d_internal_complex_scale_ldbl(_b[i], -eb);
            e[i] = ea + eb;
            top  = ( (any) &&
                     (top > e[i]) ) ? top : e[i];
            any  = true;
        }
    }

    // each brought to it
    for (i = 0u; i < _n; ++i)
    {
        const int down = ((e[i] - top) < (LDBL_MIN_EXP / 2))
                             ? (LDBL_MIN_EXP / 2) : (e[i] - top);

        nearer = ( (nearer) ||
                   ( (a[i] != 0.0L) &&
                     (down != (e[i] - top)) ) );
        a[i]   = (a[i] == 0.0L) ? a[i]
                                : d_internal_complex_scale_ldbl(a[i], down);
    }

    {
        const struct dj_internal_math_pair_ldbl sum =
            d_internal_quaternion_dot_ldbl(a, b, _n);

        // no more left than a product brought nearer may count for
        if ( (nearer) &&
             (d_internal_complex_abs_ldbl(sum.high) <
                  d_internal_math_pow2_ldbl((LDBL_MIN_EXP / 2) +
                                            (2 * LDBL_MANT_DIG) + 4)) )
        {
            return d_internal_quaternion_dot_far_ldbl(_a, _b, _n);
        }

        return d_internal_complex_part_of_ldbl(sum, top);
    }
}

// d_internal_quaternion_dot_of_ldbl
//   the sum of the _n products _a[i] _b[i], at most 4, as a part: as
// d_internal_quaternion_dot_ldbl sums them where every factor is _safe
// (d_internal_quaternion_safe_ldbl), and by dot_apart, above, otherwise.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_dot_of_ldbl(
    const long double* _a,
    const long double* _b,
    size_t             _n,
    bool               _safe
)
{
    return _safe ? d_internal_complex_part_of_ldbl(
                       d_internal_quaternion_dot_ldbl(_a, _b, _n), 0)
                 : d_internal_quaternion_dot_apart_ldbl(_a, _b, _n);
}

// d_internal_quaternion_dot_sign_ldbl
//   the sign of _a . _b, four parts each, finite: their dot product's high part.
D_MATH_FN_KERNEL long double
d_internal_quaternion_dot_sign_ldbl(
    const long double* _a,
    const long double* _b
)
{
    return d_internal_quaternion_dot_of_ldbl(
               _a, _b, 4u,
               ( (d_internal_quaternion_safe_ldbl(_a, 4u)) &&
                 (d_internal_quaternion_safe_ldbl(_b, 4u)) )).value.high;
}

// d_internal_quaternion_hamilton_ldbl
//   _out = _a _b, each part the sum of its four products (dot_of, above) in the
// order of the formula (d_quat_*_multiply_fast): x = w x' +
// x w' + y z' - z y', y = w y' - x z' + y w' + z x', z = w z' + x y' - y x' + z
// w', w = w w' - x x' - y y' - z z'.
D_MATH_FN_KERNEL void
d_internal_quaternion_hamilton_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _a,
    const long double*                    _b
)
{
    const bool safe = ( (d_internal_quaternion_safe_ldbl(_a, 4u)) &&
                        (d_internal_quaternion_safe_ldbl(_b, 4u)) );
    const long double a[4][4] = { { _a[3],  _a[0],  _a[1], -_a[2] },
                                  { _a[3], -_a[0],  _a[1],  _a[2] },
                                  { _a[3],  _a[0], -_a[1],  _a[2] },
                                  { _a[3], -_a[0], -_a[1], -_a[2] } };
    const long double b[4][4] = { { _b[0],  _b[3],  _b[2],  _b[1] },
                                  { _b[1],  _b[2],  _b[3],  _b[0] },
                                  { _b[2],  _b[1],  _b[0],  _b[3] },
                                  { _b[3],  _b[0],  _b[1],  _b[2] } };
    size_t     i    = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        _out[i] = d_internal_quaternion_dot_of_ldbl(a[i], b[i], 4u, safe);
    }

    return;
}

// d_internal_quaternion_inverse_ldbl
//   _out = 1 / _q = q* / |q|^2, q finite and not 0: each part of q* over
// |q|^2's pair (d_internal_quaternion_over_ldbl).
D_MATH_FN_KERNEL void
d_internal_quaternion_inverse_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _q
)
{
    const struct dj_internal_complex_part_ldbl n =
        d_internal_quaternion_dot_of_ldbl(
            _q, _q, 4u, d_internal_quaternion_safe_ldbl(_q, 4u));
    size_t i = 0u;

    // each part of the conjugate over the squared norm
    for (i = 0u; i < 4u; ++i)
    {
        const long double part = (i < 3u) ? -_q[i] : _q[i];

        _out[i] = d_internal_quaternion_over_ldbl(
            d_internal_math_pair_of_ldbl(part, 0.0L), n.value, -n.exponent);
    }

    return;
}

// d_internal_quaternion_divide_ldbl
//   _out = _p / _q = p q* / |q|^2 where _right, the quotient on the right, and
// q^-1 p = q* p / |q|^2 otherwise, both finite and q not 0: the numerator's
// parts (d_internal_quaternion_hamilton_ldbl), each over |q|^2's pair
// (d_internal_quaternion_over_ldbl).
D_MATH_FN_KERNEL void
d_internal_quaternion_divide_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _p,
    const long double*                    _q,
    bool                                  _right
)
{
    const long double c[4] = { -_q[0], -_q[1], -_q[2], _q[3] };
    const struct dj_internal_complex_part_ldbl n =
        d_internal_quaternion_dot_of_ldbl(
            _q, _q, 4u, d_internal_quaternion_safe_ldbl(_q, 4u));
    size_t i = 0u;

    // the numerator in its order
    d_internal_quaternion_hamilton_ldbl(_out, _right ? _p : c, _right ? c : _p);

    // each part over the squared norm
    for (i = 0u; i < 4u; ++i)
    {
        _out[i] = d_internal_quaternion_over_ldbl(
            _out[i].value, n.value, _out[i].exponent - n.exponent);
    }

    return;
}


// 1.3    The algebra in double
//------------------------------------------------------------------------------
// The product, the inverse and the quotients again, in double's pairs, for
// float's and double's where double is evaluated in its own type, as SSE
// evaluates it, and long double is not: a float's products exact in double,
// a double's by Dekker's (complex_number.h's), each sum Dot2's - as accurate as
// twice double's precision, some ten times faster than the x87's long
// double. Where double is evaluated wider, as on a 32-bit x87, and where a
// factor leaves the safe range, the families take section 1.2's kernels.
#if !D_MATH_DBL_EVAL_WIDE

// d_internal_quat_d2_safe
//   whether each of _v's _n parts is 0 or lies where Dekker's products of two
// such parts neither overflow nor lose their low parts (complex_number.h's
// d_internal_complex_safe_dbl).
D_MATH_FN_KERNEL bool
d_internal_quat_d2_safe(
    const double* _v,
    size_t        _n
)
{
    size_t i = 0u;

    // a part outside the range
    for (i = 0u; i < _n; ++i)
    {
        const double a = d_internal_complex_abs_dbl(_v[i]);

        if ( (a != 0.0) &&
             ( (a < 1e-137) ||
               (a > 1e138) ) )
        {
            return false;
        }
    }

    return true;
}

// d_internal_quat_d2_dot_exact
//   the sum of the _n products _a[i] _b[i] as a pair, from all their terms.
D_MATH_FN_COLD struct dj_internal_math_pair_dbl
d_internal_quat_d2_dot_exact(
    const double* _a,
    const double* _b,
    size_t        _n
)
{
    struct dj_internal_math_expansion_dbl e = { { 0.0 }, 0 };
    size_t i = 0u;

    for (i = 0u; i < _n; ++i)
    {
        const struct dj_internal_math_pair_dbl p =
            d_internal_complex_product_dbl(_a[i], _b[i]);

        e = d_internal_math_expansion_grow_dbl(e, p.low);
        e = d_internal_math_expansion_grow_dbl(e, p.high);
    }

    return d_internal_math_expansion_rounded_dbl(e);
}

// d_internal_quat_d2_dot
//   d_internal_quaternion_dot_ldbl in double: the sum of the _n products as a pair,
// each exact by Dekker's (complex_number.h's d_internal_complex_product_dbl), Dot2's sum;
// an exact zero +0, or the zero products' own sum.
D_MATH_FN_KERNEL struct dj_internal_math_pair_dbl
d_internal_quat_d2_dot(
    const double* _a,
    const double* _b,
    size_t        _n
)
{
    struct dj_internal_math_pair_dbl result = { 0.0, 0.0 };
    double                         high   = 0.0;
    double                         rest   = 0.0;
    double                         size   = 0.0;
    double                         zeros  = 0.0;
    bool                           zero   = true;
    size_t                         i      = 0u;

    // each product exactly, its high part into the running sum
    for (i = 0u; i < _n; ++i)
    {
        const struct dj_internal_math_pair_dbl p =
            d_internal_complex_product_dbl(_a[i], _b[i]);
        const struct dj_internal_math_pair_dbl s =
            d_internal_complex_two_sum_dbl(high, p.high);
        const double term = _a[i] * _b[i];

        high  = s.high;
        rest  = rest + (s.low + p.low);
        size  = size + d_internal_complex_abs_dbl(p.high);
        zero  = ( (zero) &&
                  (term == 0.0) );
        zeros = (i == 0u) ? term : (zeros + term);
    }

    result = d_internal_complex_two_sum_dbl(high, rest);

    if ( (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER) &&
         (d_internal_complex_abs_dbl(result.high) < (size * 0.0000152587890625)) )
    {
        result = d_internal_quat_d2_dot_exact(_a, _b, _n);
    }

    // an exact zero: +0, or the zero products' own sum
    if (result.high == 0.0)
    {
        result.high = zero ? zeros : 0.0;
        result.low  = 0.0;
    }

    return result;
}

// d_internal_quat_d2_hamilton
//   d_internal_quaternion_hamilton_ldbl in double.
D_MATH_FN_KERNEL void
d_internal_quat_d2_hamilton(
    struct dj_internal_math_pair_dbl* _out,
    const double*                   _a,
    const double*                   _b
)
{
    const double x_a[4] = { _a[3],  _a[0],  _a[1], -_a[2] };
    const double x_b[4] = { _b[0],  _b[3],  _b[2],  _b[1] };
    const double y_a[4] = { _a[3], -_a[0],  _a[1],  _a[2] };
    const double y_b[4] = { _b[1],  _b[2],  _b[3],  _b[0] };
    const double z_a[4] = { _a[3],  _a[0], -_a[1],  _a[2] };
    const double z_b[4] = { _b[2],  _b[1],  _b[0],  _b[3] };
    const double w_a[4] = { _a[3], -_a[0], -_a[1], -_a[2] };
    const double w_b[4] = { _b[3],  _b[0],  _b[1],  _b[2] };

    _out[0] = d_internal_quat_d2_dot(x_a, x_b, 4u);
    _out[1] = d_internal_quat_d2_dot(y_a, y_b, 4u);
    _out[2] = d_internal_quat_d2_dot(z_a, z_b, 4u);
    _out[3] = d_internal_quat_d2_dot(w_a, w_b, 4u);

    return;
}

// d_internal_quat_d2_over
//   d_internal_quaternion_over_ldbl in double: (_u.high + _u.low) / (_n.high +
// _n.low) as a pair, _n a sum of squares of safe values; exact in each step
// where complex_number.h's d_internal_complex_settled_dbl says so.
D_MATH_FN_KERNEL struct dj_internal_math_pair_dbl
d_internal_quat_d2_over(
    struct dj_internal_math_pair_dbl _u,
    struct dj_internal_math_pair_dbl _n
)
{
    const double                   q0     = _u.high / _n.high;
    struct dj_internal_math_pair_dbl result = { 0.0, 0.0 };

    result.high = q0;

    // a zero: itself, its sign kept
    if (q0 == 0.0)
    {
        return result;
    }

    {
        const struct dj_internal_math_pair_dbl t =
            d_internal_complex_product_dbl(q0, _n.high);
        // u - q n: u's high part less t's is exact, the two within an ulp
        const double head = (_u.high - t.high) - t.low;
        const double r    = (head + _u.low) - (q0 * _n.low);

        result = d_internal_complex_two_sum_dbl(q0, r / _n.high);
    }

    return result;
}

// d_internal_quat_d2_divide
//   d_internal_quaternion_divide_ldbl in double, _q's inverse where _p is NULL: _p
// / _q where _right, q^-1 p otherwise, both safe and q not 0, the parts over
// |q|^2's pair; whether each step was exact, as every one is but where a part
// lies too near the subnormals.
D_MATH_FN_KERNEL bool
d_internal_quat_d2_divide(
    struct dj_internal_math_pair_dbl* _out,
    const double*                   _p,
    const double*                   _q,
    bool                            _right
)
{
    const double c[4] = { -_q[0], -_q[1], -_q[2], _q[3] };
    const struct dj_internal_math_pair_dbl n =
        d_internal_quat_d2_dot(_q, _q, 4u);
    struct dj_internal_math_pair_dbl num[4] = { { 0.0, 0.0 },
                                              { 0.0, 0.0 },
                                              { 0.0, 0.0 },
                                              { 0.0, 0.0 } };
    bool   exact = true;
    size_t i     = 0u;

    // the numerator in its order: the inverse's is q* itself
    if (_p == NULL)
    {
        for (i = 0u; i < 4u; ++i)
        {
            num[i].high = c[i];
        }
    }
    else if (_right)
    {
        d_internal_quat_d2_hamilton(num, _p, c);
    }
    else
    {
        d_internal_quat_d2_hamilton(num, c, _p);
    }

    // each part over the squared norm
    for (i = 0u; i < 4u; ++i)
    {
        _out[i] = d_internal_quat_d2_over(num[i], n);
        exact   = ( (exact) &&
                    (d_internal_complex_settled_dbl(num[i], _out[i])) );
    }

    return exact;
}
#endif  // !D_MATH_DBL_EVAL_WIDE


// 1.4    Rotation
//------------------------------------------------------------------------------
// q v q^-1 and its matrix, for any q not 0: q's norm cancels, so a q a few
// steps from unit length names the rotation of q / |q|, as glTF's, Eigen's
// and GLM's unit quaternions name theirs.

// d_internal_quaternion_rotate_ldbl
//   _out = q v q^-1, the rotation _q names applied to the 3-vector _v, both
// finite and not 0: ((w^2 - |u|^2) v + 2 (u . v) u + 2 w (u x v)) / |q|^2, q
// = (u, w): the squares and products exact and their sums pairs, each part's
// three terms a pair, over |q|^2's (d_internal_quaternion_over_ldbl). Of plain
// parts the pairs alone; else each term with its power of 2. _spare, what each
// part may be off by, more as its terms cancel (section 1.8).
D_MATH_FN_KERNEL void
d_internal_quaternion_rotate_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _q,
    const long double*                    _v
)
{
    const bool plain = ( (d_internal_quaternion_is_plain_ldbl(_q, 4u)) &&
                         (d_internal_quaternion_is_plain_ldbl(_v, 3u)) );
    const bool safe  = ( (d_internal_quaternion_safe_ldbl(_q, 4u)) &&
                         (d_internal_quaternion_safe_ldbl(_v, 3u)) );
    // w^2 - |u|^2 and u x v
    const long double sq_a[4]    = { _q[3], -_q[0], -_q[1], -_q[2] };
    const long double sq_b[4]    = { _q[3],  _q[0],  _q[1],  _q[2] };
    const long double c_a[3][2]  = { { _q[1], -_q[2] },
                                     { _q[2], -_q[0] },
                                     { _q[0], -_q[1] } };
    const long double c_b[3][2]  = { { _v[2],  _v[1] },
                                     { _v[0],  _v[2] },
                                     { _v[1],  _v[0] } };
    const struct dj_internal_complex_part_ldbl a =
        d_internal_quaternion_dot_of_ldbl(sq_a, sq_b, 4u, safe);
    const struct dj_internal_complex_part_ldbl n =
        d_internal_quaternion_dot_of_ldbl(_q, _q, 4u, safe);
    const struct dj_internal_complex_part_ldbl b =
        d_internal_quaternion_dot_of_ldbl(_q, _v, 3u, safe);
    size_t i = 0u;

    // each part's three terms, the last two halved, over |q|^2
    for (i = 0u; i < 3u; ++i)
    {
        const struct dj_internal_complex_part_ldbl c =
            d_internal_quaternion_dot_of_ldbl(c_a[i], c_b[i], 2u, safe);
        struct dj_internal_complex_part_ldbl s = { { 0.0L, 0.0L }, 0 };

        if (plain)
        {
            const struct dj_internal_math_pair_ldbl t1 =
                d_internal_math_pair_product_ldbl(
                    a.value, d_internal_math_pair_of_ldbl(_v[i], 0.0L));
            const struct dj_internal_math_pair_ldbl t2 =
                d_internal_math_pair_product_ldbl(
                    b.value, d_internal_math_pair_of_ldbl(2.0L * _q[i], 0.0L));
            const struct dj_internal_math_pair_ldbl t3 =
                d_internal_math_pair_product_ldbl(
                    c.value, d_internal_math_pair_of_ldbl(2.0L * _q[3], 0.0L));
            const long double size = (d_internal_complex_abs_ldbl(t1.high) +
                                      d_internal_complex_abs_ldbl(t2.high)) +
                                     d_internal_complex_abs_ldbl(t3.high);

            s.value   = d_internal_math_pair_sum_ldbl(
                d_internal_math_pair_sum_ldbl(t1, t2), t3);
            _spare[i] = (size == 0.0L)
                ? 0.0L
                : ((s.value.high == 0.0L)
                       ? d_internal_quaternion_power_ldbl(1000)
                       : (d_internal_quaternion_spare_ldbl() *
                          (size / d_internal_complex_abs_ldbl(s.value.high))));
        }
        else
        {
            const struct dj_internal_complex_part_ldbl t1 =
                d_internal_complex_part_product_ldbl(
                    a, d_internal_complex_part_scaled_ldbl(_v[i]));
            struct dj_internal_complex_part_ldbl t2 =
                d_internal_complex_part_product_ldbl(
                    b, d_internal_complex_part_scaled_ldbl(_q[i]));
            struct dj_internal_complex_part_ldbl t3 =
                d_internal_complex_part_product_ldbl(
                    c, d_internal_complex_part_scaled_ldbl(_q[3]));

            t2.exponent = t2.exponent + 1;
            t3.exponent = t3.exponent + 1;
            s           = d_internal_quaternion_sum_ldbl(
                d_internal_quaternion_sum_ldbl(t1, t2), t3);
            _spare[i]   = d_internal_quaternion_spare_ldbl() *
                          ((d_internal_quaternion_ratio_ldbl(t1, s) +
                            d_internal_quaternion_ratio_ldbl(t2, s)) +
                           d_internal_quaternion_ratio_ldbl(t3, s));
        }

        _out[i] = d_internal_quaternion_over_ldbl(
            s.value, n.value, s.exponent - n.exponent);
    }

    return;
}

// d_internal_quaternion_matrix3_largest_ldbl
//   the index of the largest of 4x^2 = 1 + m00 - m11 - m22, 4y^2, 4z^2 and 4w^2 =
// 1 + m00 + m11 + m22 for the rotation matrix _m, w first among equals, then x, y
// and z: by the entries themselves, two of the four differing by twice a sum or a
// difference of two, so that it is the same whatever long double is.
D_MATH_FN_KERNEL size_t
d_internal_quaternion_matrix3_largest_ldbl(
    const long double* _m
)
{
    const long double x = _m[0];
    const long double y = _m[4];
    const long double z = _m[8];
    size_t            k = 3u;

    if (y < -z)
    {
        k = 0u;
    }

    if ( (k == 3u) ? (x < -z)
                   : (y > x) )
    {
        k = 1u;
    }

    if ( (k == 3u) ? (x < -y)
                   : (z > ((k == 0u) ? x : y)) )
    {
        k = 2u;
    }

    return k;
}

// d_internal_quaternion_to_matrix3_ldbl
//   _out (3 x 3, by rows) = the rotation matrix of _q, finite and not 0: [w^2 +
// x^2 - y^2 - z^2, 2 (x y - w z), 2 (x z + w y); 2 (x y + w z), w^2 - x^2 +
// y^2 - z^2, 2 (y z - w x); 2 (x z - w y), 2 (y z + w x), w^2 - x^2 - y^2 +
// z^2] / |q|^2, each numerator a pair of exact products, over |q|^2's pair.
D_MATH_FN_KERNEL void
d_internal_quaternion_to_matrix3_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _q
)
{
    const bool        safe = d_internal_quaternion_safe_ldbl(_q, 4u);
    const long double x    = _q[0];
    const long double y    = _q[1];
    const long double z    = _q[2];
    const long double w    = _q[3];
    const long double diagonal[3][4] = { { w,  x, -y, -z },
                                         { w, -x,  y, -z },
                                         { w, -x, -y,  z } };
    const long double wxyz[4]        = { w,  x,  y,  z };
    // the others by rows, each halved: a b + c d, a and c, then b and d
    const long double left[6][2]     = { { x, -w }, { x,  w }, { x,  w },
                                         { y, -w }, { x, -w }, { y,  w } };
    const long double right[6][2]    = { { y,  z }, { z,  y }, { y,  z },
                                         { z,  x }, { z,  y }, { z,  x } };
    const struct dj_internal_complex_part_ldbl n =
        d_internal_quaternion_dot_of_ldbl(_q, _q, 4u, safe);
    size_t k = 0u;
    size_t i = 0u;

    // each entry over |q|^2
    for (i = 0u; i < 9u; ++i)
    {
        const bool on = ((i % 4u) == 0u);
        const struct dj_internal_complex_part_ldbl s =
            on ? d_internal_quaternion_dot_of_ldbl(diagonal[i / 4u], wxyz, 4u,
                                                   safe)
               : d_internal_quaternion_dot_of_ldbl(left[k], right[k], 2u,
                                                   safe);

        _out[i] = d_internal_quaternion_over_ldbl(
            s.value, n.value, (s.exponent - n.exponent) + (on ? 0 : 1));
        k       = on ? k : (k + 1u);
    }

    return;
}
"""


# the kernels that take a square root and nothing else: once with the core's
# _c root, a constant expression, once with the C library's; a correctly
# rounded root either way, so the two give the same bits.
QUAT_KERNELS_ROOT = r"""

// 1.@SUB@    @TITLE@
//------------------------------------------------------------------------------
// @PROSE@

// d_internal_quaternion_root@KS@_ldbl
//   the square root of the pair _s, _s.high normal and positive, as a pair
// (hyperbolic.h's section 1.2).
@KQ@ struct dj_internal_math_pair_ldbl
d_internal_quaternion_root@KS@_ldbl(
    struct dj_internal_math_pair_ldbl _s
)
{
    return d_internal_math_sqrt_pair_from_ldbl(_s, @SQRT@(_s.high));
}

// d_internal_quaternion_norm@KS@_ldbl
//   |_v|, _n parts, at most 4, as a part: +inf where one is infinite, a NaN
// one a NaN, +0 for 0; otherwise v scaled to a largest part in [1, 2), the sum
// of its exact squares as a pair (d_internal_quaternion_dot_ldbl), and its root
// - the norm to some 2^-2P of it.
@KQ@ struct dj_internal_complex_part_ldbl
d_internal_quaternion_norm@KS@_ldbl(
    const long double* _v,
    size_t             _n
)
{
    // an infinite part: an infinite norm, a NaN beside it or not
    if (d_internal_quaternion_has_inf_ldbl(_v, _n))
    {
        return d_internal_complex_part_exact_ldbl(
            d_internal_math_infinity_ldbl());
    }

    // a NaN part
    if (d_internal_quaternion_has_nan_ldbl(_v, _n))
    {
        return d_internal_complex_part_exact_ldbl(d_internal_math_nan_ldbl());
    }

    // a zero vector: +0
    if (d_internal_quaternion_is_zero_ldbl(_v, _n))
    {
        return d_internal_complex_part_exact_ldbl(0.0L);
    }

    {
        const int   e    = d_internal_quaternion_exponent_ldbl(_v, _n);
        long double v[4] = { 0.0L, 0.0L, 0.0L, 0.0L };

        d_internal_quaternion_scale_all_ldbl(v, _v, _n, -e);

        return d_internal_complex_part_of_ldbl(
            d_internal_quaternion_root@KS@_ldbl(
                d_internal_quaternion_dot_ldbl(v, v, _n)), e);
    }
}

// d_internal_quaternion_size@KS@_ldbl
//   |_l|, _l four finite parts, as a part: the root of the sum of their
// squares, a pair, each part first taken to the largest's binade where any has
// a power of 2 or is not plain (complex_number.h's is_plain); +0 for 0.
@KQ@ struct dj_internal_complex_part_ldbl
d_internal_quaternion_size@KS@_ldbl(
    const struct dj_internal_complex_part_ldbl* _l
)
{
    const long double high[4] = { _l[0].value.high, _l[1].value.high,
                                  _l[2].value.high, _l[3].value.high };
    const bool plain = ( (_l[0].exponent == 0)  &&
                         (_l[1].exponent == 0)  &&
                         (_l[2].exponent == 0)  &&
                         (_l[3].exponent == 0)  &&
                         (d_internal_quaternion_is_plain_ldbl(high, 4u)) );
    struct dj_internal_math_pair_ldbl square = { 0.0L, 0.0L };
    bool                              any    = false;
    int                               top    = 0;
    size_t                            i      = 0u;

    // zero: no binade to scale by
    if (d_internal_quaternion_is_zero_ldbl(high, 4u))
    {
        return d_internal_complex_part_exact_ldbl(0.0L);
    }

    // the largest's binade
    for (i = 0u; ( (!plain) &&
                   (i < 4u) ); ++i)
    {
        if (high[i] != 0.0L)
        {
            const int e = _l[i].exponent +
                          d_internal_complex_exponent_ldbl(high[i]);

            top = ( (any) &&
                    (top > e) ) ? top : e;
            any = true;
        }
    }

    // the squares' sum
    for (i = 0u; i < 4u; ++i)
    {
        const struct dj_internal_math_pair_ldbl l =
            d_internal_complex_pair_shifted_ldbl(_l[i].value,
                                                 _l[i].exponent - top);

        square = d_internal_math_pair_sum_ldbl(
            square, d_internal_math_pair_product_ldbl(l, l));
    }

    return d_internal_complex_part_of_ldbl(
        d_internal_quaternion_root@KS@_ldbl(square), top);
}

// d_internal_quaternion_unit@KS@_ldbl
//   _out = _l / |_l|, _l four finite parts, each over their size
// (d_internal_quaternion_over_ldbl). A zero _l is left as it is.
@KQ@ void
d_internal_quaternion_unit@KS@_ldbl(
    struct dj_internal_complex_part_ldbl*       _out,
    const struct dj_internal_complex_part_ldbl* _l
)
{
    const struct dj_internal_complex_part_ldbl n =
        d_internal_quaternion_size@KS@_ldbl(_l);
    size_t i = 0u;

    // each part over the norm, or as it is, signs of zero included
    for (i = 0u; i < 4u; ++i)
    {
        _out[i] = (n.value.high == 0.0L)
                      ? _l[i]
                      : d_internal_quaternion_over_ldbl(
                            _l[i].value, n.value, _l[i].exponent - n.exponent);
    }

    return;
}

// d_internal_quaternion_normalize@KS@_ldbl
//   _out = _q / |q| (d_internal_quaternion_unit@KS@_ldbl). A zero q is left as it
// is; a NaN part makes each a NaN; an infinite part, none a NaN, the direction
// of the infinities (d_internal_quaternion_direction_ldbl), the limit of q /
// |q|.
@KQ@ void
d_internal_quaternion_normalize@KS@_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _q
)
{
    // a NaN part: no direction
    if (d_internal_quaternion_has_nan_ldbl(_q, 4u))
    {
        d_internal_quaternion_fill_nan_ldbl(_out, 4u);

        return;
    }

    // an infinite part: the direction of the infinities
    if (d_internal_quaternion_has_inf_ldbl(_q, 4u))
    {
        d_internal_quaternion_direction_ldbl(_out, _q, 4u);

        return;
    }

    {
        const struct dj_internal_complex_part_ldbl l[4] = {
            d_internal_complex_part_exact_ldbl(_q[0]),
            d_internal_complex_part_exact_ldbl(_q[1]),
            d_internal_complex_part_exact_ldbl(_q[2]),
            d_internal_complex_part_exact_ldbl(_q[3]) };

        d_internal_quaternion_unit@KS@_ldbl(_out, l);
    }

    return;
}

// d_internal_quaternion_from_matrix3@KS@_ldbl
//   _out = the unit quaternion of the rotation matrix _m (3 x 3, by rows), w
// >= 0, by Shepperd's method: of 4w^2 = 1 + m00 + m11 + m22, 4x^2 = 1 + m00 -
// m11 - m22, 4y^2 = 1 - m00 + m11 - m22 and 4z^2 = 1 - m00 - m11 + m22, each
// summed as a pair, the largest (w first among equals, then x, y and z) -
// at least 1, as the four sum to 4 - gives its part, its root over 2, and
// the others are the off-diagonal sums and differences over 4 times it; then
// all four negated where w is negative, so that q is the one of q and -q with
// w >= 0. A matrix a few steps from orthogonal gives a quaternion as many
// from unit length. A NaN or infinite entry: a NaN in each part. _spare, what each
// part may be off by: the algebra's, but of entries that Dekker's products would
// take past the range all of it, for section 1.8 to settle.
@KQ@ void
d_internal_quaternion_from_matrix3@KS@_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _m
)
{
    const long double one[4] = { 1.0L, 1.0L, 1.0L, 1.0L };
    const long double cx[4]  = { 1.0L,  _m[0], -_m[4], -_m[8] };
    const long double cy[4]  = { 1.0L, -_m[0],  _m[4], -_m[8] };
    const long double cz[4]  = { 1.0L, -_m[0], -_m[4],  _m[8] };
    const long double cw[4]  = { 1.0L,  _m[0],  _m[4],  _m[8] };
    const size_t      k      = d_internal_quaternion_matrix3_largest_ldbl(_m);
    const bool        finite = d_internal_quaternion_finite_ldbl(_m, 9u);
    size_t            i      = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        _spare[i] = ( (!finite) ||
                      (d_internal_quaternion_safe_ldbl(_m, 9u)) )
                        ? d_internal_quaternion_spare_ldbl()
                        : d_internal_quaternion_power_ldbl(1000);
    }

    // a NaN or an infinity: no rotation
    if (!finite)
    {
        d_internal_quaternion_fill_nan_ldbl(_out, 4u);

        return;
    }

    {
        // the largest candidate
        const struct dj_internal_math_pair_ldbl c =
            d_internal_quaternion_dot_ldbl(
                (k == 0u) ? cx : ((k == 1u) ? cy : ((k == 2u) ? cz : cw)),
                one, 4u);

        {
            const struct dj_internal_math_pair_ldbl s =
                d_internal_quaternion_root@KS@_ldbl(c);
            // 4 times the part: twice the root
            const struct dj_internal_math_pair_ldbl den =
                d_internal_math_pair_of_ldbl(2.0L * s.high, 2.0L * s.low);
            // the other three parts' numerators, in x, y, z, w order
            const long double m01 = _m[1];
            const long double m02 = _m[2];
            const long double m10 = _m[3];
            const long double m12 = _m[5];
            const long double m20 = _m[6];
            const long double m21 = _m[7];
            struct dj_internal_math_pair_ldbl num[4] = { { 0.0L, 0.0L },
                                                       { 0.0L, 0.0L },
                                                       { 0.0L, 0.0L },
                                                       { 0.0L, 0.0L } };

            // the off-diagonal sums and differences k's part divides
            if (k == 0u)
            {
                num[1] = d_internal_math_two_sum_ldbl(m01, m10);
                num[2] = d_internal_math_two_sum_ldbl(m02, m20);
                num[3] = d_internal_math_two_sum_ldbl(m21, -m12);
            }
            else if (k == 1u)
            {
                num[0] = d_internal_math_two_sum_ldbl(m01, m10);
                num[2] = d_internal_math_two_sum_ldbl(m12, m21);
                num[3] = d_internal_math_two_sum_ldbl(m02, -m20);
            }
            else if (k == 2u)
            {
                num[0] = d_internal_math_two_sum_ldbl(m02, m20);
                num[1] = d_internal_math_two_sum_ldbl(m12, m21);
                num[3] = d_internal_math_two_sum_ldbl(m10, -m01);
            }
            else
            {
                num[0] = d_internal_math_two_sum_ldbl(m21, -m12);
                num[1] = d_internal_math_two_sum_ldbl(m02, -m20);
                num[2] = d_internal_math_two_sum_ldbl(m10, -m01);
            }

            // k's part the root over 2, the others over 4 times it
            for (i = 0u; i < 4u; ++i)
            {
                _out[i] = (i == k) ?
                    d_internal_complex_part_of_ldbl(s, -1) :
                    d_internal_quaternion_over_ldbl(num[i], den, 0);
            }
        }
    }

    // q or -q: the one with w >= 0
    if (_out[3].value.high < 0.0L)
    {
        for (i = 0u; i < 4u; ++i)
        {
            _out[i] = d_internal_complex_part_negated_ldbl(_out[i]);
        }
    }

    return;
}

// d_internal_quaternion_from_two_vectors@KS@_ldbl
//   _out = the unit quaternion of the shortest rotation turning the direction
// of _a into _b's, both 3-vectors: (a x b, |a| |b| + a . b) normalized, the
// sum's cancellation, where a . b < 0, avoided as |a x b|^2 / (|a| |b| - a .
// b), each term a pair. Where the two are exactly opposed, the half turn about
// the axis a x e_k, e_k the unit vector of a's smallest part (the first among
// equals). A zero vector: no rotation, the identity; a NaN or an infinite
// part: a NaN in each part.
@KQ@ void
d_internal_quaternion_from_two_vectors@KS@_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _a,
    const long double*                    _b
)
{
    const struct dj_internal_complex_part_ldbl zero =
        d_internal_complex_part_exact_ldbl(0.0L);
    struct dj_internal_complex_part_ldbl q[4] = { { { 0.0L, 0.0L }, 0 },
                                                  { { 0.0L, 0.0L }, 0 },
                                                  { { 0.0L, 0.0L }, 0 },
                                                  { { 0.0L, 0.0L }, 0 } };

    // a NaN or an infinity: no rotation
    if ( (!d_internal_quaternion_finite_ldbl(_a, 3u)) ||
         (!d_internal_quaternion_finite_ldbl(_b, 3u)) )
    {
        d_internal_quaternion_fill_nan_ldbl(_out, 4u);

        return;
    }

    // a zero vector names no direction: the identity
    if ( (d_internal_quaternion_is_zero_ldbl(_a, 3u)) ||
         (d_internal_quaternion_is_zero_ldbl(_b, 3u)) )
    {
        _out[0] = zero;
        _out[1] = zero;
        _out[2] = zero;
        _out[3] = d_internal_complex_part_exact_ldbl(1.0L);

        return;
    }

    {
        const bool safe = ( (d_internal_quaternion_safe_ldbl(_a, 3u)) &&
                            (d_internal_quaternion_safe_ldbl(_b, 3u)) );
        const long double c_a[3][2] = { { _a[1], -_a[2] },
                                        { _a[2], -_a[0] },
                                        { _a[0], -_a[1] } };
        const long double c_b[3][2] = { { _b[2],  _b[1] },
                                        { _b[0],  _b[2] },
                                        { _b[1],  _b[0] } };
        const struct dj_internal_complex_part_ldbl d =
            d_internal_quaternion_dot_of_ldbl(_a, _b, 3u, safe);
        // |a| |b|, the root of the product of the squared norms
        const struct dj_internal_complex_part_ldbl squares =
            d_internal_complex_part_product_ldbl(
                d_internal_quaternion_even_ldbl(
                    d_internal_quaternion_dot_of_ldbl(_a, _a, 3u, safe)),
                d_internal_quaternion_even_ldbl(
                    d_internal_quaternion_dot_of_ldbl(_b, _b, 3u, safe)));
        const struct dj_internal_complex_part_ldbl m =
            d_internal_complex_part_of_ldbl(
                d_internal_quaternion_root@KS@_ldbl(squares.value),
                squares.exponent / 2);
        struct dj_internal_complex_part_ldbl cc = zero;
        size_t                               i  = 0u;

        // a x b, and its square
        for (i = 0u; i < 3u; ++i)
        {
            q[i] = d_internal_quaternion_own_ldbl(
                d_internal_quaternion_dot_of_ldbl(c_a[i], c_b[i], 2u, safe));
            cc   = d_internal_quaternion_sum_ldbl(
                cc, d_internal_complex_part_product_ldbl(q[i], q[i]));
        }

        // |a| |b| + a . b, as a sum where the two agree in sign, and 0 where a
        // and b are exactly opposed
        if (d.value.high >= 0.0L)
        {
            q[3] = d_internal_quaternion_sum_ldbl(m, d);
        }
        else if (cc.value.high != 0.0L)
        {
            const struct dj_internal_complex_part_ldbl den =
                d_internal_quaternion_sum_ldbl(
                    m, d_internal_complex_part_negated_ldbl(d));

            q[3] = d_internal_quaternion_over_ldbl(
                cc.value, den.value, cc.exponent - den.exponent);
        }
    }

    // exactly opposed: a half turn about an axis perpendicular to a
    if ( (q[0].value.high == 0.0L) &&
         (q[1].value.high == 0.0L) &&
         (q[2].value.high == 0.0L) &&
         (q[3].value.high == 0.0L) )
    {
        // a x e_k, e_k along a's smallest part
        const size_t k = d_internal_quaternion_smallest_ldbl(_a);

        q[(k + 1u) % 3u] =
            d_internal_complex_part_exact_ldbl(_a[(k + 2u) % 3u]);
        q[(k + 2u) % 3u] =
            d_internal_complex_part_exact_ldbl(-_a[(k + 1u) % 3u]);
    }

    d_internal_quaternion_unit@KS@_ldbl(_out, q);

    return;
}

// d_internal_quaternion_nlerp@KS@_ldbl
//   _out = the normalized linear interpolation from _a (t = 0) to _b (t = 1),
// along the shorter arc - b negated where a . b < 0, as q and -q are one
// rotation: ((1 - t) a + t b) / |...|, the sum's parts pairs
// (d_internal_quaternion_lerp_ldbl). A NaN or an infinite part, of t too: a NaN
// in each part. _spare, what each part may be off by, more as its products or the
// largest part's cancel (section 1.8).
@KQ@ void
d_internal_quaternion_nlerp@KS@_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _a,
    const long double*                    _b,
    long double                           _t
)
{
    struct dj_internal_complex_part_ldbl l[4] = { { { 0.0L, 0.0L }, 0 },
                                                  { { 0.0L, 0.0L }, 0 },
                                                  { { 0.0L, 0.0L }, 0 },
                                                  { { 0.0L, 0.0L }, 0 } };
    struct dj_internal_complex_part_ldbl size[4] = { { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 } };
    long double flip = 1.0L;
    size_t      i    = 0u;

    // a NaN or an infinity: nothing to interpolate
    if ( (!d_internal_quaternion_finite_ldbl(_a, 4u)) ||
         (!d_internal_quaternion_finite_ldbl(_b, 4u)) ||
         (!d_internal_quaternion_finite_ldbl(&_t, 1u)) )
    {
        d_internal_quaternion_fill_nan_ldbl(_out, 4u);

        for (i = 0u; i < 4u; ++i)
        {
            _spare[i] = 0.0L;
        }

        return;
    }

    flip = (d_internal_quaternion_dot_sign_ldbl(_a, _b) < 0.0L) ? -1.0L : 1.0L;

    // each part of the line, the shorter arc's end
    for (i = 0u; i < 4u; ++i)
    {
        l[i] = d_internal_quaternion_lerp_ldbl(&size[i], _a[i], flip * _b[i],
                                               _t);
    }

    d_internal_quaternion_unit@KS@_ldbl(_out, l);

    // a part's own products, and the norm's over the largest part, at most the
    // norm; a part that is 0 of two zeros is 0 whatever the norm
    {
        const long double all = d_internal_quaternion_ratio_ldbl(
            d_internal_quaternion_both_ldbl(
                d_internal_quaternion_both_ldbl(size[0], size[1]),
                d_internal_quaternion_both_ldbl(size[2], size[3])),
            d_internal_quaternion_larger_ldbl(
                d_internal_quaternion_larger_ldbl(l[0], l[1]),
                d_internal_quaternion_larger_ldbl(l[2], l[3])));

        for (i = 0u; i < 4u; ++i)
        {
            _spare[i] = (size[i].value.high == 0.0L)
                ? 0.0L
                : (d_internal_quaternion_spare_ldbl() *
                   (d_internal_quaternion_ratio_ldbl(size[i], l[i]) + all));
        }
    }

    return;
}
"""


QUAT_KERNELS_FUNCTIONS = r"""

// 1.7    The pure bodies' functions
//------------------------------------------------------------------------------
// The exponential, logarithm, square root and real powers of a quaternion
// are the complex ones in its plane (S275): q = w + v, r = |v|, u = v / r,
// f(q) = Re f(w + r i) + u Im f(w + r i) - for a vector part along im alone
// the complex function itself (each family's section 6). r and u's parts are
// pairs and a power of 2, as every value they take on the way is, and
// complex_number.h's exponential, logarithm and angle take them so (its section
// 3.1). Each is a constant expression from C++14, and gives in _spare what each
// part may be off by, in units of 2^-(P + 1) of itself, by which a family settles
// it (section 1.8); a part of v that is 0 gives an exact one.

// dj_internal_quaternion_plane_ldbl
//   struct: a quaternion's plane: the point w + r i, r = |v|, and v's
// direction u.
struct dj_internal_quaternion_plane_ldbl
{
    long double                          w;
    struct dj_internal_complex_part_ldbl r;
    struct dj_internal_complex_part_ldbl u[3];
};

// d_internal_quaternion_plane_c_ldbl
//   _q's plane, its vector part not 0 and no part a NaN: v scaled to a largest
// part in [1, 2) for its norm, and u each part of v over that. A part of v
// infinite: r +inf and u the direction of v's infinities
// (d_internal_quaternion_direction_ldbl).
D_MATH_FN_KERNEL struct dj_internal_quaternion_plane_ldbl
d_internal_quaternion_plane_c_ldbl(
    const long double* _q
)
{
    struct dj_internal_quaternion_plane_ldbl result =
        { 0.0L,
          { { 0.0L, 0.0L }, 0 },
          { { { 0.0L, 0.0L }, 0 },
            { { 0.0L, 0.0L }, 0 },
            { { 0.0L, 0.0L }, 0 } } };
    long double v[3] = { _q[0], _q[1], _q[2] };
    size_t      i    = 0u;

    result.w = _q[3];
    result.r = d_internal_quaternion_norm_c_ldbl(v, 3u);

    // an infinite part of v: along v's infinities
    if (d_internal_quaternion_has_inf_ldbl(v, 3u))
    {
        d_internal_quaternion_direction_ldbl(result.u, v, 3u);

        return result;
    }

    // u = v / |v|
    for (i = 0u; i < 3u; ++i)
    {
        result.u[i] = d_internal_quaternion_over_ldbl(
            d_internal_math_pair_of_ldbl(v[i], 0.0L), result.r.value,
            -result.r.exponent);
    }

    return result;
}

// d_internal_quaternion_lift_ldbl
//   _out = Re _f + u Im _f, u _p's direction (d_internal_quaternion_along_ldbl).
D_MATH_FN_KERNEL void
d_internal_quaternion_lift_ldbl(
    struct dj_internal_complex_part_ldbl*           _out,
    const struct dj_internal_quaternion_plane_ldbl* _p,
    struct dj_internal_complex_parts_ldbl           _f
)
{
    size_t i = 0u;

    // the imaginary part along u
    for (i = 0u; i < 3u; ++i)
    {
        _out[i] = d_internal_quaternion_along_ldbl(_p->u[i], _f.part[1]);
    }

    _out[3] = _f.part[0];

    return;
}

// d_internal_quaternion_cis_ldbl
//   cos _t + i sin _t of a finite part _t: of a little one 1 - t^2 / 2 and t (1
// - t^2 / 6), t at its own power of 2.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_quaternion_cis_ldbl(
    struct dj_internal_complex_part_ldbl _t
)
{
    const long double little = d_internal_complex_little_ldbl();
    const struct dj_internal_math_pair_ldbl t =
        d_internal_complex_pair_shifted_ldbl(_t.value, _t.exponent);

    if ( (t.high < little) &&
         (t.high > -little) )
    {
        const long double square = t.high * t.high;

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, -(square / 2.0L)), 0),
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(
                    _t.value.high,
                    _t.value.low - (_t.value.high * (square / 6.0L))),
                _t.exponent));
    }

    return d_internal_complex_cis_of_ldbl(t);
}

// d_internal_quaternion_turned_spare_ldbl
//   what the part _k of _c, the cosine and the sine of the angle _t, may be off
// by, _t itself off by _error, both in units of 2^-(P + 1) of themselves: what
// every part may (d_internal_math_spare_ldbl), and the angle's error by as much
// as the other part is the greater; 2^1000, which nothing decides, where that
// leaves not even the sign.
D_MATH_FN_KERNEL long double
d_internal_quaternion_turned_spare_ldbl(
    struct dj_internal_complex_parts_ldbl _c,
    int                                   _k,
    struct dj_internal_complex_part_ldbl  _t,
    long double                           _error
)
{
    const long double moved = _error * d_internal_quaternion_magnitude_ldbl(_t);

    if (moved > d_internal_math_pow2_ldbl(LDBL_MANT_DIG - 4))
    {
        return d_internal_quaternion_power_ldbl(1000);
    }

    return d_internal_math_spare_ldbl() +
           (moved * d_internal_quaternion_ratio_ldbl(_c.part[1 - _k],
                                                     _c.part[_k]));
}

// d_internal_quaternion_spares_ldbl
//   _spare = _im for each of the three parts along _u, 0 for one that is 0, and
// _re for the fourth.
D_MATH_FN_KERNEL void
d_internal_quaternion_spares_ldbl(
    long double*       _spare,
    const long double* _u,
    long double        _im,
    long double        _re
)
{
    size_t i = 0u;

    for (i = 0u; i < 3u; ++i)
    {
        _spare[i] = (_u[i] == 0.0L) ? 0.0L : _im;
    }

    _spare[3] = _re;

    return;
}

// d_internal_quaternion_axis_ldbl
//   _out = the rotation of _angle radians about _axis, a 3-vector: (a sin(t / 2),
// cos(t / 2)), a the axis over its norm, not 0, or where _unit as it is; both
// finite.
D_MATH_FN_KERNEL void
d_internal_quaternion_axis_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _axis,
    long double                           _angle,
    bool                                  _unit
)
{
    struct dj_internal_complex_part_ldbl half =
        d_internal_complex_part_scaled_ldbl(_angle);
    size_t i = 0u;

    // its half, exactly; a zero its own
    if (half.value.high != 0.0L)
    {
        half.exponent = half.exponent - 1;
    }

    {
        const struct dj_internal_complex_parts_ldbl c =
            d_internal_quaternion_cis_ldbl(half);
        const struct dj_internal_complex_part_ldbl n =
            _unit ? d_internal_complex_part_exact_ldbl(1.0L)
                  : d_internal_quaternion_norm_c_ldbl(_axis, 3u);

        for (i = 0u; i < 3u; ++i)
        {
            const struct dj_internal_complex_part_ldbl t =
                d_internal_quaternion_along_ldbl(
                    d_internal_complex_part_scaled_ldbl(_axis[i]), c.part[1]);

            _out[i] = _unit ? t
                            : d_internal_quaternion_over_ldbl(
                                  t.value, n.value, t.exponent - n.exponent);
        }

        _out[3] = c.part[0];
    }

    d_internal_quaternion_spares_ldbl(_spare, _axis,
                                      d_internal_math_spare_ldbl(),
                                      d_internal_math_spare_ldbl());

    return;
}

// d_internal_quaternion_log_abs_ldbl
//   log |_q|, _q finite and not 0, as a part: half the logarithm of |q|^2
// (complex_number.h's log_of, where _full to the pairs' own precision), which
// is summed exactly where it is from 1/2 to 2, however near 1, and elsewhere
// of q scaled to a largest part in [1, 2); where the largest part is +-1 and
// the others little, half the sum of the others' squares.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_quaternion_log_abs_ldbl(
    const long double* _q,
    bool               _full
)
{
    const int   e    = d_internal_quaternion_exponent_ldbl(_q, 4u);
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    size_t      ones = 0u;
    size_t      i    = 0u;

    // the parts that are +-1, taken out, and those that are not little
    for (i = 0u; i < 4u; ++i)
    {
        const long double a = d_internal_complex_abs_ldbl(_q[i]);

        if (a == 1.0L)
        {
            ++ones;
        }
        else
        {
            ones = ones + ((a < d_internal_complex_little_ldbl()) ? 0u : 2u);
            q[i] = _q[i];
        }
    }

    // +-1 and little others: log(1 + s) / 2 of s, their squares' sum
    if (ones == 1u)
    {
        int k = 0;

        // none: |q| is 1
        if (d_internal_quaternion_is_zero_ldbl(q, 4u))
        {
            return d_internal_complex_part_exact_ldbl(0.0L);
        }

        k = d_internal_quaternion_exponent_ldbl(q, 4u);
        d_internal_quaternion_scale_all_ldbl(q, q, 4u, -k);

        return d_internal_complex_part_of_ldbl(
            d_internal_quaternion_dot_ldbl(q, q, 4u), (2 * k) - 1);
    }

    d_internal_quaternion_scale_all_ldbl(q, _q, 4u, -e);

    {
        const struct dj_internal_math_pair_ldbl square =
            d_internal_quaternion_dot_ldbl(q, q, 4u);

        // |q|^2 from 1/2 to 2: exactly
        if ( ( (e == 0) &&
               (square.high <= 2.0L) ) ||
             ( (e == -1) &&
               (square.high >= 2.0L) &&
               (square.high <= 8.0L) ) )
        {
            struct dj_internal_math_expansion_ldbl w = { { 0.0L }, 0 };

            for (i = 0u; i < 4u; ++i)
            {
                const struct dj_internal_math_pair_ldbl s =
                    d_internal_math_product_exact_ldbl(_q[i], _q[i]);

                w = d_internal_math_expansion_grow_ldbl(w, s.low);
                w = d_internal_math_expansion_grow_ldbl(w, s.high);
            }

            return d_internal_complex_part_of_ldbl(
                d_internal_complex_log_of_sum_ldbl(
                    w, (e == 0) ? square.high : (square.high / 4.0L), _full),
                -1);
        }

        return d_internal_complex_part_of_ldbl(
            d_internal_complex_log_of_ldbl(
                square.high, d_internal_math_pair_of_ldbl(square.low, 0.0L),
                2 * e, _full), -1);
    }
}

// d_internal_quaternion_exp_c_ldbl
//   _out = e^q = e^w (cos r + u sin r), _q's vector part not along im alone
// and no part a NaN; where w or r is infinite, complex_number.h's values.
D_MATH_FN_KERNEL void
d_internal_quaternion_exp_c_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _q
)
{
    const struct dj_internal_quaternion_plane_ldbl p =
        d_internal_quaternion_plane_c_ldbl(_q);
    const struct dj_complex_ldbl z = d_internal_complex_make_ldbl(
        p.w, d_internal_complex_scale_ldbl(p.r.value.high, p.r.exponent));

    // an infinite part, or a norm past the largest long double
    if (!d_internal_complex_finite_ldbl(z))
    {
        const long double spare =
            d_internal_quaternion_finite_ldbl(_q, 4u)
                ? d_internal_quaternion_power_ldbl(1000) : 0.0L;

        d_internal_quaternion_lift_ldbl(_out, &p,
                                        d_internal_complex_exp_parts_ldbl(z));
        d_internal_quaternion_spares_ldbl(_spare, _q, spare, spare);

        return;
    }

    {
        const struct dj_internal_complex_parts_ldbl c =
            d_internal_quaternion_cis_ldbl(p.r);
        // r's own: a few of its pair's last places
        const long double error = d_internal_math_pow2_ldbl(12 - LDBL_MANT_DIG);

        d_internal_quaternion_lift_ldbl(
            _out, &p,
            d_internal_complex_exp_along_ldbl(
                d_internal_math_pair_of_ldbl(p.w, 0.0L), c));
        d_internal_quaternion_spares_ldbl(
            _spare, _q,
            d_internal_quaternion_turned_spare_ldbl(c, 1, p.r, error),
            d_internal_quaternion_turned_spare_ldbl(c, 0, p.r, error));
    }

    return;
}

// d_internal_quaternion_log_c_ldbl
//   _out = log q = log|q| + u atan2(r, w), _q's vector part not along im alone
// and no part a NaN; where one is infinite, complex_number.h's values.
D_MATH_FN_KERNEL void
d_internal_quaternion_log_c_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _q
)
{
    const struct dj_internal_quaternion_plane_ldbl p =
        d_internal_quaternion_plane_c_ldbl(_q);

    d_internal_quaternion_lift_ldbl(
        _out, &p,
        d_internal_quaternion_finite_ldbl(_q, 4u)
            ? d_internal_complex_parts_of_ldbl(
                  d_internal_quaternion_log_abs_ldbl(_q, false),
                  d_internal_complex_arg_of_ldbl(
                      d_internal_complex_part_exact_ldbl(p.w), p.r, false))
            : d_internal_complex_log_parts_ldbl(
                  d_internal_complex_make_ldbl(p.w, p.r.value.high)));
    d_internal_quaternion_spares_ldbl(_spare, _q, d_internal_math_spare_ldbl(),
                                      d_internal_math_spare_ldbl());

    return;
}

// d_internal_quaternion_sqrt_c_ldbl
//   _out = sqrt q, the principal root, its real part >= 0, Kahan's: t =
// sqrt((|w| + |q|) / 2), then t + v / 2t for w >= 0 and r / 2t + u t for w < 0,
// w and |q| taken at an even power of 2. _q's vector part not along im alone and
// no part a NaN; where one is infinite, complex_number.h's values.
D_MATH_FN_KERNEL void
d_internal_quaternion_sqrt_c_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _q
)
{
    const struct dj_internal_quaternion_plane_ldbl p =
        d_internal_quaternion_plane_c_ldbl(_q);

    d_internal_quaternion_spares_ldbl(_spare, _q,
                                      d_internal_quaternion_spare_ldbl(),
                                      d_internal_quaternion_spare_ldbl());

    // an infinite part
    if (!d_internal_quaternion_finite_ldbl(_q, 4u))
    {
        d_internal_quaternion_lift_ldbl(
            _out, &p,
            d_internal_complex_sqrt_parts_ldbl(
                d_internal_complex_make_ldbl(p.w, p.r.value.high)));

        return;
    }

    {
        const int   e    = d_internal_quaternion_exponent_ldbl(_q, 4u);
        // half the even binade at or below the largest part's
        const int   h    = (e - (((e % 2) + 2) % 2)) / 2;
        long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
        size_t      i    = 0u;

        d_internal_quaternion_scale_all_ldbl(q, _q, 4u, -2 * h);

        {
            const struct dj_internal_math_pair_ldbl twice =
                d_internal_math_pair_sum_ldbl(
                    d_internal_math_pair_of_ldbl(
                        d_internal_complex_abs_ldbl(q[3]), 0.0L),
                    d_internal_quaternion_root_c_ldbl(
                        d_internal_quaternion_dot_ldbl(q, q, 4u)));
            const struct dj_internal_math_pair_ldbl t =
                d_internal_quaternion_root_c_ldbl(
                    d_internal_math_pair_of_ldbl(twice.high / 2.0L,
                                                 twice.low / 2.0L));

            // w >= 0: t, and v / 2t
            if (p.w >= 0.0L)
            {
                for (i = 0u; i < 3u; ++i)
                {
                    _out[i] = d_internal_quaternion_over_ldbl(
                        d_internal_math_pair_of_ldbl(_q[i], 0.0L), t, -h - 1);
                }

                _out[3] = d_internal_complex_part_of_ldbl(t, h);

                return;
            }

            // w < 0: r / 2t, and u t
            for (i = 0u; i < 3u; ++i)
            {
                _out[i] = d_internal_quaternion_along_ldbl(
                    p.u[i], d_internal_complex_part_of_ldbl(t, h));
            }

            _out[3] = d_internal_quaternion_over_ldbl(p.r.value, t,
                                                      p.r.exponent - h - 1);
        }
    }

    return;
}

// d_internal_quaternion_pow_whole_ldbl
//   _out = q^_n, _q finite and not 0, _n an int not 0: q^k = a + b v with a and
// b real, as v^2 = -|v|^2, so that no root is taken: (a + b v)(c + d v) = (a c -
// b d |v|^2) + (a d + b c) v, by repeated squaring in pairs, as
// complex_number.h's whole powers are (S370); for _n < 0, (a - b v) / (a^2 + b^2
// |v|^2) at the end.
D_MATH_FN_KERNEL void
d_internal_quaternion_pow_whole_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    const long double*                    _q,
    int                                   _n
)
{
    const unsigned count = (_n < 0) ? (0u - (unsigned)_n)
                                    : (unsigned)_n;
    const long     limit = 4L * ((long)LDBL_MAX_EXP + (long)LDBL_MANT_DIG);
    const int      e     = d_internal_quaternion_exponent_ldbl(_q, 4u);
    const struct dj_internal_math_pair_ldbl one =
        d_internal_math_pair_of_ldbl(1.0L, 0.0L);
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_math_pair_ldbl     minus = { 0.0L, 0.0L };
    struct dj_internal_complex_power_ldbl base  =
        { { 0.0L, 0.0L }, { 0.0L, 0.0L }, 0L };
    struct dj_internal_complex_power_ldbl m =
        { { 0.0L, 0.0L }, { 0.0L, 0.0L }, 0L };
    unsigned bit = 1u;
    int      eb  = 0;
    size_t   i   = 0u;

    // q 2^-e, its a and b w and 1, and -|v|^2
    d_internal_quaternion_scale_all_ldbl(q, _q, 4u, -e);
    minus   = d_internal_math_pair_negated_ldbl(
        d_internal_quaternion_dot_ldbl(q, q, 3u));
    base.re = d_internal_math_pair_of_ldbl(q[3], 0.0L);
    base.im = one;
    base.e  = (long)e;
    m       = base;

    // the highest bit
    while ( (bit <= (count / 2u)) &&
            (bit < 0x40000000u) )
    {
        bit = bit * 2u;
    }

    for (bit = bit / 2u; bit > 0u; bit = bit / 2u)
    {
        int pass = 0;

        // squared, and where the bit is set times q
        for (pass = 0; pass < (((count & bit) != 0u) ? 2 : 1); ++pass)
        {
            const struct dj_internal_complex_power_ldbl f =
                (pass == 0) ? m : base;
            const struct dj_internal_complex_power_ldbl g = m;

            m.re = d_internal_complex_pair_dot_ldbl(
                g.re, f.re,
                d_internal_math_pair_product_ldbl(g.im, f.im), minus);
            m.im = d_internal_complex_pair_dot_ldbl(g.re, f.im, g.im, f.re);
            m.e  = g.e + f.e;
            m    = d_internal_complex_power_rescaled_ldbl(m);
        }

        // far past either end: the clamp keeps e in a long
        if (m.e > limit)
        {
            m.e = limit;
        }
        else if (m.e < -limit)
        {
            m.e = -limit;
        }
    }

    // the inverse's
    if (_n < 0)
    {
        const struct dj_internal_math_pair_ldbl n =
            d_internal_complex_pair_dot_ldbl(
                m.re, m.re, d_internal_math_pair_product_ldbl(m.im, m.im),
                d_internal_math_pair_negated_ldbl(minus));

        m.re = d_internal_math_pair_quotient_ldbl(m.re, n);
        m.im = d_internal_math_pair_quotient_ldbl(
            d_internal_math_pair_negated_ldbl(m.im), n);
        m.e  = -m.e;
    }

    // b, which may lie far below a, to its own binade
    if (m.im.high != 0.0L)
    {
        eb   = d_internal_complex_exponent_ldbl(m.im.high);
        m.im = d_internal_complex_pair_shifted_ldbl(m.im, -eb);
    }

    // b v, each part of v at its own power of 2, and a
    for (i = 0u; i < 3u; ++i)
    {
        _out[i] = d_internal_complex_part_product_ldbl(
            d_internal_complex_part_of_ldbl(m.im, ((int)m.e - e) + eb),
            d_internal_complex_part_scaled_ldbl(_q[i]));
    }

    _out[3] = d_internal_complex_part_of_ldbl(m.re, (int)m.e);

    return;
}

// d_internal_quaternion_pow_spares_ldbl
//   _spare for _out = _q^_p, v's parts and w's, _error what the larger of |v| and
// |w| may be off by: more as either is less than the other, but where _turns,
// the angle a multiple of pi/2 by p and exact; 2^1000, which nothing decides,
// where not even a sign is left.
D_MATH_FN_KERNEL void
d_internal_quaternion_pow_spares_ldbl(
    long double*                                _spare,
    const struct dj_internal_complex_part_ldbl* _out,
    const long double*                          _q,
    long double                                 _error,
    bool                                        _turns
)
{
    const long double none = d_internal_quaternion_power_ldbl(1000);
    // |v| by its largest part, at most 1.8 of which it is
    const struct dj_internal_complex_part_ldbl im =
        d_internal_quaternion_larger_ldbl(
            d_internal_quaternion_larger_ldbl(_out[0], _out[1]), _out[2]);

    if (_turns)
    {
        d_internal_quaternion_spares_ldbl(
            _spare, _q, d_internal_math_spare_ldbl() + _error,
            d_internal_math_spare_ldbl() + _error);

        return;
    }

    if (_error > d_internal_math_pow2_ldbl(LDBL_MANT_DIG - 4))
    {
        d_internal_quaternion_spares_ldbl(_spare, _q, none, none);

        return;
    }

    d_internal_quaternion_spares_ldbl(
        _spare, _q,
        d_internal_math_spare_ldbl() +
            (_error * (1.0L + (4.0L * d_internal_quaternion_ratio_ldbl(
                                          _out[3], im)))),
        d_internal_math_spare_ldbl() +
            (_error * (1.0L + (4.0L * d_internal_quaternion_ratio_ldbl(
                                          im, _out[3])))));

    return;
}

// d_internal_quaternion_pow_c_ldbl
//   _out = q^_p = exp(p log q), p real: q^0 is 1; a whole p, from -2^30 to
// 2^30, pow_whole's; w = 0 r^p (cos + u sin)(p pi/2), by turns; else |q|^p (cos +
// u sin)(p atan2(r, w)), the logarithm and the angle pairs. _q's vector part not
// along im alone and no part a NaN; where one is infinite, or p past
// 2^(EMAX/2), complex_number.h's values, the last for section 1.8 to settle.
D_MATH_FN_KERNEL void
d_internal_quaternion_pow_c_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _q,
    long double                           _p
)
{
    const struct dj_internal_quaternion_plane_ldbl p =
        d_internal_quaternion_plane_c_ldbl(_q);
    const long double size = d_internal_complex_abs_ldbl(_p);

    // an infinite part, or a p whose products would overflow; and 1
    if ( (!d_internal_quaternion_finite_ldbl(_q, 4u)) ||
         (_p == 0.0L)                                 ||
         (size > d_internal_math_pow2_ldbl(LDBL_MAX_EXP / 2)) )
    {
        const long double spare =
            ( (!d_internal_quaternion_finite_ldbl(_q, 4u))   ||
              (_p == 0.0L)                                   ||
              (size > LDBL_MAX) ) ? 0.0L
                                  : d_internal_quaternion_power_ldbl(1000);

        d_internal_quaternion_spares_ldbl(_spare, _q, spare, spare);
        d_internal_quaternion_lift_ldbl(
            _out, &p,
            d_internal_complex_pow_parts_ldbl(
                d_internal_complex_make_ldbl(
                    p.w, d_internal_complex_scale_ldbl(p.r.value.high,
                                                       p.r.exponent)),
                d_internal_complex_make_ldbl(_p, 0.0L)));

        return;
    }

    // whole
    if ( (_p >= -1073741824.0L) &&
         (_p <= 1073741824.0L)  &&
         (d_internal_math_floor_pure_ldbl(_p) == _p) )
    {
        d_internal_quaternion_pow_whole_ldbl(_out, _q, (int)_p);
        d_internal_quaternion_pow_spares_ldbl(
            _spare, _out, _q,
            size * d_internal_math_pow2_ldbl(7 - LDBL_MANT_DIG), false);

        return;
    }

    {
        // p at its own binade, so that a little one's products keep their bits
        const struct dj_internal_complex_part_ldbl a =
            d_internal_complex_part_scaled_ldbl(_p);
        const bool full = d_internal_complex_pow_is_full_ldbl(
            d_internal_complex_abs_ldbl(_p));
        const struct dj_internal_complex_part_ldbl l =
            d_internal_quaternion_log_abs_ldbl(_q, full);
        // |log q| at most, and p log q's error: 2^-(P + 28) of it, or 2^(6 -
        // 2P) where it is carried further
        const long double most =
            3.2L + d_internal_quaternion_magnitude_ldbl(l);
        const long double error = (size * most) *
            (full ? d_internal_math_pow2_ldbl(8 - LDBL_MANT_DIG)
                  : 0.000000007450580596923828125L);

        d_internal_quaternion_lift_ldbl(
            _out, &p,
            d_internal_complex_exp_along_ldbl(
                d_internal_complex_pair_shifted_ldbl(
                    d_internal_math_pair_product_ldbl(a.value, l.value),
                    a.exponent + l.exponent),
                (p.w == 0.0L)
                    ? d_internal_complex_turn_parts_ldbl(_p, true)
                    : d_internal_quaternion_cis_ldbl(
                          d_internal_complex_part_product_ldbl(
                              a, d_internal_complex_arg_of_ldbl(
                                  d_internal_complex_part_exact_ldbl(p.w),
                                  p.r, full)))));
        // by turns, a p whose products lay below the normal numbers is none
        d_internal_quaternion_pow_spares_ldbl(
            _spare, _out, _q,
            ( (p.w == 0.0L) &&
              (size < (((LDBL_MIN / LDBL_EPSILON) / LDBL_EPSILON) /
                       LDBL_EPSILON)) )
                ? d_internal_quaternion_power_ldbl(1000) : error,
            (p.w == 0.0L));
    }

    return;
}

// d_internal_quaternion_slerp_c_ldbl
//   _out = the spherical linear interpolation from _a (t = 0) to _b (t = 1),
// both unit quaternions, along the shorter arc - b negated where a . b < 0:
// sin((1 - t) theta) / sin theta a + sin(t theta) / sin theta b, theta = 2
// atan2(|a - b|, |a + b|), the angle between them accurate near 0 as acos(a
// . b) is not; at theta = 0, (1 - t) a + t b (d_internal_quaternion_lerp_ldbl).
// a at t = 0 and b at t = 1 exactly. A NaN or an infinite part, of t too: a NaN
// in each part. _spare as nlerp has it, a sine's own error the greater as its
// angle lies nearer a multiple of pi.
D_MATH_FN_KERNEL void
d_internal_quaternion_slerp_c_ldbl(
    struct dj_internal_complex_part_ldbl* _out,
    long double*                          _spare,
    const long double*                    _a,
    const long double*                    _b,
    long double                           _t
)
{
    long double b[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl diff[4] = { { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 } };
    struct dj_internal_complex_part_ldbl sum[4]  = { { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 },
                                                     { { 0.0L, 0.0L }, 0 } };
    size_t      i    = 0u;

    // a NaN or an infinity: nothing to interpolate
    if ( (!d_internal_quaternion_finite_ldbl(_a, 4u)) ||
         (!d_internal_quaternion_finite_ldbl(_b, 4u)) ||
         (!d_internal_quaternion_finite_ldbl(&_t, 1u)) )
    {
        d_internal_quaternion_fill_nan_ldbl(_out, 4u);

        for (i = 0u; i < 4u; ++i)
        {
            _spare[i] = 0.0L;
        }

        return;
    }

    // a t whose products would overflow: section 1.8 settles every part
    if ( (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER) &&
         (d_internal_complex_abs_ldbl(_t) >
              d_internal_math_pow2_ldbl(LDBL_MAX_EXP / 2)) )
    {
        for (i = 0u; i < 4u; ++i)
        {
            _out[i]   = d_internal_complex_part_exact_ldbl(0.0L);
            _spare[i] = d_internal_quaternion_power_ldbl(1000);
        }

        return;
    }

    {
        const long double flip =
            (d_internal_quaternion_dot_sign_ldbl(_a, _b) < 0.0L) ? -1.0L : 1.0L;
        long double part = 1.0L;

        // half of each part, where two of them may sum past the largest value:
        // the chords' ratio is the same
        for (i = 0u; i < 4u; ++i)
        {
            if ( (d_internal_complex_abs_ldbl(_a[i]) > (LDBL_MAX * 0.25L)) ||
                 (d_internal_complex_abs_ldbl(_b[i]) > (LDBL_MAX * 0.25L)) )
            {
                part = 0.5L;
            }
        }

        // the shorter arc's end, and the chords to it and through it, exactly
        for (i = 0u; i < 4u; ++i)
        {
            b[i]          = flip * _b[i];
            diff[i].value = d_internal_math_two_sum_ldbl(part * _a[i],
                                                         -(part * b[i]));
            sum[i].value  = d_internal_math_two_sum_ldbl(part * _a[i],
                                                         part * b[i]);
        }
    }

    {
        const struct dj_internal_complex_part_ldbl half =
            d_internal_complex_arg_of_ldbl(
                d_internal_quaternion_size_c_ldbl(sum),
                d_internal_quaternion_size_c_ldbl(diff), false);

        // no angle: the line
        if (half.value.high == 0.0L)
        {
            for (i = 0u; i < 4u; ++i)
            {
                struct dj_internal_complex_part_ldbl size =
                    { { 0.0L, 0.0L }, 0 };

                _out[i]   = d_internal_quaternion_lerp_ldbl(&size, _a[i], b[i],
                                                            _t);
                _spare[i] = d_internal_quaternion_spare_ldbl() *
                            d_internal_quaternion_ratio_ldbl(size, _out[i]);
            }

            return;
        }

        {
            const struct dj_internal_complex_part_ldbl theta =
                d_internal_complex_part_of_ldbl(half.value, half.exponent + 1);
            const struct dj_internal_complex_part_ldbl s =
                d_internal_quaternion_cis_ldbl(theta).part[1];
            // sin((1 - t) theta) and sin(t theta), each over sin theta
            const struct dj_internal_complex_part_ldbl t_a =
                d_internal_complex_part_product_ldbl(
                    d_internal_complex_part_of_ldbl(
                        d_internal_math_two_sum_ldbl(1.0L, -_t), 0), theta);
            const struct dj_internal_complex_part_ldbl t_b =
                d_internal_complex_part_product_ldbl(
                    d_internal_complex_part_scaled_ldbl(_t), theta);
            const struct dj_internal_complex_parts_ldbl c_a =
                d_internal_quaternion_cis_ldbl(t_a);
            const struct dj_internal_complex_parts_ldbl c_b =
                d_internal_quaternion_cis_ldbl(t_b);
            const struct dj_internal_complex_part_ldbl s_a = c_a.part[1];
            const struct dj_internal_complex_part_ldbl s_b = c_b.part[1];
            // each quotient's error, theta's 2^-(P + 27) of it
            const long double e_a = d_internal_math_spare_ldbl() +
                d_internal_quaternion_turned_spare_ldbl(
                    c_a, 1, t_a, 0.00000001490116119384765625L);
            const long double e_b = d_internal_math_spare_ldbl() +
                d_internal_quaternion_turned_spare_ldbl(
                    c_b, 1, t_b, 0.00000001490116119384765625L);
            const struct dj_internal_complex_part_ldbl f_a =
                d_internal_complex_part_of_ldbl(
                    d_internal_math_pair_quotient_ldbl(s_a.value, s.value),
                    s_a.exponent - s.exponent);
            const struct dj_internal_complex_part_ldbl f_b =
                d_internal_complex_part_of_ldbl(
                    d_internal_math_pair_quotient_ldbl(s_b.value, s.value),
                    s_b.exponent - s.exponent);

            // each part of the arc
            for (i = 0u; i < 4u; ++i)
            {
                const struct dj_internal_complex_part_ldbl p =
                    d_internal_complex_part_product_ldbl(
                        f_a, d_internal_complex_part_scaled_ldbl(_a[i]));
                const struct dj_internal_complex_part_ldbl q =
                    d_internal_complex_part_product_ldbl(
                        f_b, d_internal_complex_part_scaled_ldbl(b[i]));

                _out[i]   = d_internal_quaternion_sum_ldbl(p, q);
                // of two zeros a zero, whose sign is the sines' too
                _spare[i] = ( (_a[i] == 0.0L) &&
                              (_b[i] == 0.0L) )
                    ? (((e_a + e_b) > 1.0L)
                           ? d_internal_quaternion_power_ldbl(1000) : 0.0L)
                    : ((e_a * d_internal_quaternion_ratio_ldbl(p, _out[i])) +
                       (e_b * d_internal_quaternion_ratio_ldbl(q, _out[i])));
            }
        }
    }

    return;
}
"""
