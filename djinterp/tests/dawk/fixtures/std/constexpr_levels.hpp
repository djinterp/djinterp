/* constexpr_levels.hpp: each constexpr level holds only what its standard
   lets a constexpr function hold */

D_CONSTEXPR_INLINE int d_sum_inline(int _count)
{
    int total = 0;

    for (int at = 0; at < _count; ++at)
    {
        total += at;
    }

    return total;
}

D_CONSTEXPR_CPP14_INLINE int d_sum_from_14(int _count)
{
    int total = 0;

    for (int at = 0; at < _count; ++at)
    {
        total += at;
    }

    return total;
}

D_CONSTEXPR_CPP14_INLINE int d_tried_at_14(int _value)
{
    try
    {
        return _value;
    }
    catch (...)
    {
        return 0;
    }
}

D_CONSTEXPR_CPP20 int d_tried_from_20(int _value)
{
    try
    {
        return _value;
    }
    catch (...)
    {
        return 0;
    }
}

D_CONSTEXPR_CPP20_INLINE int d_jumps_at_20(int _value)
{
    if (_value < 0)
    {
        goto done;
    }

    _value += 1;

done:
    return _value;
}

D_CONSTEXPR_CPP17 int d_kept_at_17(int _value)
{
    static const int base = 7;

    return _value + base;
}

D_CONSTEXPR_CPP23_INLINE int d_kept_from_23(int _value)
{
    static const int base = 7;

    if (_value < 0)
    {
        goto done;
    }

    _value += base;

done:
    return _value;
}

#if D_ENV_LANG_IS_CPP14_OR_HIGHER
D_CONSTEXPR int d_guarded(int _count)
{
    int total = 0;

    while (total < _count)
    {
        total += 1;
    }

    return total;
}
#endif
