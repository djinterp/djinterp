/* spacing.c: blank lines, initializers, documentation, includes */
#include "./spacing.h"  // corresponding header
#include <stddef.h>     // size_t


/*
d_spacing_return
  positive: a return right after a statement, and one after a comment that
has no line above it; negative: a return opening its block, and one after a
blank line.
*/
int
d_spacing_return(
    int _a
)
{
    int b = _a;
    return b;
}

/*
d_spacing_comment
  see d_spacing_return.
*/
int
d_spacing_comment(
    int _a
)
{
    if (_a)
    {
        return 1;
    }

    int b = _a;
    // the comment has no line above it
    return b;
}

/*
d_spacing_if
  positive: a statement right after an if; negative: an if that closes
its block.
*/
int
d_spacing_if(
    int _a
)
{
    int b = 0;

    if (_a)
    {
        b = 1;
    }
    b += 2;

    while (b > 0)
    {
        if (b > 1)
        {
            --b;
        }
    }

    return b;
}



/*
d_spacing_three
  positive: three empty lines above; negative: none of its lines.
*/
int
d_spacing_three(
    void
)
{
    int uninitialized;


    uninitialized = 3;

    return uninitialized;
}

/*
d_spacing_filled
  negative: a static local, and a buffer filled before it is read, said so
after it and above it (#111).
*/
size_t
d_spacing_filled(
    char* _out
)
{
    static size_t calls;
    char          line[8];  // filled before it is read
    // filled before it is read, so left uninitialized (#111)
    char          name[8];

    line[0] = name[0] = _out[0];

    return ++calls + (size_t)line[0];
}

/*
d_spacing_const
  positive: a const object, which C leaves uninitialized, and a pointer to
const.
*/
size_t
d_spacing_const(
    void
)
{
    const size_t limit;
    const char*  text;

    (void)text;

    return limit;
}

/*
d_spacing_table
  negative: the members of a struct the function defines for itself.
*/
int
d_spacing_table(
    void
)
{
    static const struct
    {
        const char* name;
        int         value;
    } table[] = { { "a", 1 } };

    return table[0].value;
}

int
d_spacing_undocumented(
    void
)
{
    return 0;
}

// positive: a static definition with neither its contract nor a comment
// opening with its name above it
static int
d_internal_spacing_static(
    void
)
{
    return 0;
}

/**
 * @brief Negative: a static definition with its contract above it.
 *
 * @return zero.
 */
static int
d_internal_spacing_static_contract(
    void
)
{
    return 0;
}

/**
 * @brief Negative: a D_STATIC definition, file-local unless a module's tests
 *        turn it off, with its contract above it.
 *
 * @return zero.
 */
D_STATIC
int
d_internal_spacing_d_static(
    void
)
{
    return 0;
}

// positive: a D_STATIC definition with neither its contract nor a comment
// opening with its name above it
D_STATIC
int
d_internal_spacing_d_static_bare(
    void
)
{
    return 0;
}

/**
 * @brief Negative: a D_STATIC_INLINE definition, file-local, with its contract
 *        above it.
 *
 * @return zero.
 */
D_STATIC_INLINE
int
d_internal_spacing_static_inline(
    void
)
{
    return 0;
}

// positive: a D_STATIC_INLINE definition with neither its contract nor a
// comment opening with its name above it
D_STATIC_INLINE
int
d_internal_spacing_static_inline_bare(
    void
)
{
    return 0;
}
