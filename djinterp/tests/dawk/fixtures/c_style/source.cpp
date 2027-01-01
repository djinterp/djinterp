/* source.cpp: the source-file rules, read as C++ */
#include "./source.hpp"
// std
#include <cstddef>     // std::size_t
#include <functional>  // std::less
#include <string>      // std::string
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
d_source::declared
  positive: a pointer to const, which is not const itself, and a
fundamental type; negative: a using-declaration, const objects their
default constructors build (one whose template takes a pointer among them),
a constexpr object, and a brace after a name's bounds.
*/
std::size_t
d_source::declared() const
{
    using std::begin;
    const std::string            none;
    const std::less<const char*> before;
    constexpr std::less<int>     order;
    char                         buffer[16]{};
    char                         grid[2][3]{};
    const char*                  text;
    int                          count;

    (void)text;
    count = 0;

    return none.size() + (std::size_t)before("a", "b") +
           (std::size_t)order(1, 2) + (std::size_t)buffer[0] +
           (std::size_t)grid[0][0] + (std::size_t)count;
}

/*
d_source_hook
  negative: a definition after a linkage carries the comment that names it.
*/
extern "C"
int
d_source_hook()
{
    return 3;
}

extern "C"
int
d_source_bare_hook()
{
    return 4;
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
