/* source.cpp: the source-file rules, read as C++ */
#include "./source.hpp"
// std
#include <cstddef>  // std::size_t
// djinterp
#include "./c/source.h"  // negative: the C face, its stem the same, is not
                         // the corresponding header

NS_DJINTERP

/*
d_source::value
  negative: a member's comment may name it with its class.
*/
int
d_source::value() const
{
    return 0;
}

/*
d_source::operator+
  negative: and an operator with its symbol.
*/
int
d_source::operator+(
    int _a
) const
{
    return _a;
}

int
d_source::bare() const
{
    const d_source copy(*this);
    const d_source braced{*this};

    return copy.value() + braced.value();
}

/*
d_source::~d_source
  negative: a destructor with its class and its tilde.
*/
d_source::~d_source()
{}

namespace
{

/**
 * @brief Negative: a helper in an unnamed namespace carries its contract.
 *
 * @return one.
 */
int
d_source_helper()
{
    return 1;
}

// positive: a helper in an unnamed namespace with neither its contract nor
// its name above it
int
d_source_bare_helper()
{
    return 2;
}

// d_source_state
//   struct: negative and positive, for members defined in their class.
struct d_source_state
{
    /**
     * @brief Negative: a member defined in its class carries its contract.
     */
    d_source_state()
        : count(0)
    {}

    // positive: a member defined in its class with neither
    void reset()
    {
        count = 0;

        return;
    }

    int count;
};

}   // namespace


#define D_SOURCE_BARE 1

// SOURCE_UNPREFIXED
//   macro: positive -- no D_ prefix.
#define SOURCE_UNPREFIXED 2

// NS_SOURCE
//   macro: negative -- a namespace macro is spelled NS_.
#define NS_SOURCE D_NAMESPACE(source)

// D_SOURCE_CALL
//   macro: positive, as advice -- function-like.
#define D_SOURCE_CALL(x) (x)

NS_END  // djinterp
