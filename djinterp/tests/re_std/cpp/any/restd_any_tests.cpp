/*******************************************************************************
* djinterp [re_std]                                          restd_any_tests.cpp
*
* re_std any test suite implementation:
*   Out-of-line definitions for the helper types declared in
* restd_any_tests.hpp, and the suite's module of nine blocks.
*
*
* path:      /tests/re_std/cpp/any/restd_any_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.11.23
*******************************************************************************/

// djinterp
#include "restd_any_tests.hpp"


namespace restd_any_tests
{


// ===========================================================================
// I.   COUNTED IMPLEMENTATION
// ===========================================================================

static int s_counted_alive = 0;
static int s_counted_total = 0;
static int s_counted_next  = 1;


Counted::Counted()
    : m_id(s_counted_next++),
      m_payload(0)
{
    ++s_counted_alive;
    ++s_counted_total;
}


Counted::Counted(
    int _payload
)
    : m_id(s_counted_next++),
      m_payload(_payload)
{
    ++s_counted_alive;
    ++s_counted_total;
}


Counted::Counted(
    const Counted& _other
)
    : m_id(s_counted_next++),
      m_payload(_other.m_payload)
{
    ++s_counted_alive;
    ++s_counted_total;
}


Counted&
Counted::operator=(
    const Counted& _other
)
{
    if (this != &_other)
    {
        m_payload = _other.m_payload;
    }
    return *this;
}


Counted::~Counted()
{
    --s_counted_alive;
}


int
Counted::id() const RE_STD_NOEXCEPT
{
    return m_id;
}


int
Counted::payload() const RE_STD_NOEXCEPT
{
    return m_payload;
}


int
Counted::alive() RE_STD_NOEXCEPT
{
    return s_counted_alive;
}


int
Counted::total_constructed() RE_STD_NOEXCEPT
{
    return s_counted_total;
}


void
Counted::reset_counts() RE_STD_NOEXCEPT
{
    s_counted_alive = 0;
    s_counted_total = 0;
    s_counted_next  = 1;
}


// ===========================================================================
// II.  LARGETYPE IMPLEMENTATION
// ===========================================================================

LargeType::LargeType()
    : m_marker(0)
{
    for (int i = 0; i < 256; ++i)
    {
        m_buf[i] = static_cast<char>(i & 0xff);
    }
}


LargeType::LargeType(
    int _marker
)
    : m_marker(_marker)
{
    for (int i = 0; i < 256; ++i)
    {
        m_buf[i] = static_cast<char>((i + _marker) & 0xff);
    }
}


LargeType::LargeType(
    const LargeType& _other
)
    : m_marker(_other.m_marker)
{
    for (int i = 0; i < 256; ++i)
    {
        m_buf[i] = _other.m_buf[i];
    }
}


bool
LargeType::operator==(
    const LargeType& _other
) const
{
    if (m_marker != _other.m_marker)
    {
        return false;
    }
    for (int i = 0; i < 256; ++i)
    {
        if (m_buf[i] != _other.m_buf[i])
        {
            return false;
        }
    }
    return true;
}


// ===========================================================================
// III. POLYMORPHIC TYPES
// ===========================================================================

Base::~Base()
{}


int
Base::kind() const
{
    return 1;
}


Derived::Derived()
    : m_extra(0)
{}


Derived::Derived(
    int _extra
)
    : m_extra(_extra)
{}


int
Derived::kind() const
{
    return 2;
}


// ===========================================================================
// IV.  THROW-ON-COPY
// ===========================================================================

ThrowOnCopy::ThrowOnCopy()
{}


ThrowOnCopy::ThrowOnCopy(
    const ThrowOnCopy&
)
{
#if RE_STD_HAS_EXCEPTIONS
    throw std::exception();
#endif
}


// ===========================================================================
// V.   AGGREGATE
// ===========================================================================

Aggregate::Aggregate()
    : m_a(0),
      m_b(0.0)
{}


Aggregate::Aggregate(
    int    _a,
    double _b
)
    : m_a(_a),
      m_b(_b)
{}


bool
Aggregate::operator==(
    const Aggregate& _other
) const
{
    return ( (m_a == _other.m_a) &&
             (m_b == _other.m_b) );
}


// ===========================================================================
// VI.  FUNCTION-POINTER TARGETS
// ===========================================================================

int
dummy_function()
{
    return 42;
}


int
dummy_function_with_args(
    int _a,
    int _b
)
{
    return (_a + _b);
}


}  // namespace restd_any_tests


// ===========================================================================
// THE MODULE
// ===========================================================================

/*
restd_any_tests_spec
  The suite's module: the nine blocks, each from its file's provider, made
on the first call and kept.
*/
const struct dj_test_module_spec*
restd_any_tests_spec(void)
{
    static struct dj_test_block_spec  blocks[9];
    static struct dj_test_module_spec module;
    static bool                       made = false;

    if (!made)
    {
        blocks[0] = restd_any_construction_block();
        blocks[1] = restd_any_observers_block();
        blocks[2] = restd_any_retrieval_block();
        blocks[3] = restd_any_modifiers_block();
        blocks[4] = restd_any_any_cast_block();
        blocks[5] = restd_any_make_any_block();
        blocks[6] = restd_any_constexpr_tier_block();
        blocks[7] = restd_any_std_compat_block();
        blocks[8] = restd_any_edge_block();

        module.name       = "any";
        module.descriptor = "re_std/cpp/any: re_std::any, any_cast, make_any "
                            "and bad_any_cast";
        module.blocks     = blocks;
        module.count      = sizeof(blocks) / sizeof(blocks[0]);
        made              = true;
    }

    return &module;
}
