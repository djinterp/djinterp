/*******************************************************************************
* djinterp [desc]                                                desc_registry.h
*
*   Describers by name. A program that knows a type when it is compiled names
* its describer there - D_DESC_OF(dj_arena) in C, units<dj_arena> in C++ -
* which costs nothing to find, and where it is missing the program does not
* build. A program that has only a type's name as it runs, an interpreter's
* or a debugger's or a tool's that takes one on its command line, finds the
* describer in a name registry.
*   A registry is a table of names in order, each with its type's
* description. The program's is static and ready before the program runs,
* and a program opts into it a type at a time:
*     D_DESC_REGISTER(route);                   // the program's own type
*     type = d_desc_registry_find(d_desc_registry(), "route");
*   A registry may have a parent, where what it does not hold is looked for.
* dj_desc_of_registry is a fixed registry of every type this library
* describes; made the parent of the program's, it has all of them found,
* and takes none of its room:
*     d_desc_registry_set_parent(d_desc_registry(), &dj_desc_of_registry);
* D_CFG_DESC_REGISTRY 2 builds the program's registry so, with no call to
* make.
*   Two names find a type: the one it is registered by, its name in C
* ("dj_arena"), and the one its options go by ("arena", as in
* desc.arena.ring), where one type alone has it.
*
*   A registry is written by one thread at a time: register before the
* program starts its threads, or keep them out of each other's way. Finding
* reads alone, so any number of threads find at once while none writes.
*
* HOW TO USE
* ----------
*   Include desc_registry.h and link djinterp_c_desc_of. Register the types
* to be found by name with D_DESC_REGISTER, and remove one that is going away
* - a plug-in's, as it is unloaded - with d_desc_registry_remove. Then
* d_desc_registry_find gives a name's description, d_desc_write_named
* describes an object by its type's name, d_desc_registry_next lists the
* names in order, and d_desc_registry_suggest says what a name that finds
* nothing may have meant. A program's own registry, a script's say, is a
* struct dj_desc_registry over the caller's array (d_desc_registry_init).
*   A debugger calls d_desc_show, which writes to the standard error stream:
*     call d_desc_show("dj_arena", &arena)
*   Not to be mistaken for D_DESC_REGISTER, d_desc_register (desc_options.h)
* registers desc's settings.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Whether a name is
* found is never chosen at run time, and an object described by its type's
* name is described as desc's options say for the type (desc.style,
* desc.format and the rest, desc_options.h). A type registered is not
* declared to them: d_desc_declare (desc_units.h) lets a run set them for it
* alone.
*
* CONFIGURATION
* -------------
*   cfg_desc_of.h: D_CFG_DESC_REGISTRY, which types the program's registry
* finds; D_CFG_DESC_REGISTRY_TYPES, its room; D_CFG_DESC_REGISTRY_SHOW,
* whether d_desc_show is built.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/desc_registry.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REGISTRIES
    ----------
    1.  A registry
         1.  dj_desc_registry_status
         2.  dj_desc_named
         3.  dj_desc_registry
    2.  The library's types
         1.  dj_desc_of_registry
    3.  The program's registry
    4.  A caller's own
2.  REGISTERING
    -----------
    1.  By the type
         1.  D_DESC_REGISTER
         2.  D_DESC_REGISTER_AS
    2.  By the registry
3.  FINDING
    -------
    1.  By name
    2.  Every name
    3.  Did you mean
4.  DESCRIBING BY NAME
    ------------------
*/

#ifndef DJINTERP_C_DESC_OF_DESC_REGISTRY_H
#define DJINTERP_C_DESC_OF_DESC_REGISTRY_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../djinterp.h"                      // framework root
#include "../../util/ostream/ostream.h"          // struct dj_ostream
#include "../desc_units.h"                       // struct dj_desc_type
#include "../../../config/c/desc/cfg_desc_of.h"  // D_CFG_DESC_REGISTRY
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  REGISTRIES
//==============================================================================

// 1.1    A registry
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_registry_status
//   enum: what a call that changes a registry did. A refusal is negative.
enum dj_desc_registry_status
{
    D_DESC_REGISTRY_DONE    = 0,   // as asked
    D_DESC_REGISTRY_HELD    = 1,   // the name was this type's already
    D_DESC_REGISTRY_INVALID = -1,  // a null argument, an empty name, a table
                                   // out of order, or a parent's descendant
    D_DESC_REGISTRY_TAKEN   = -2,  // the name is another type's
    D_DESC_REGISTRY_FULL    = -3,  // no room is left, or there is none
    D_DESC_REGISTRY_ABSENT  = -4   // no such name
};

// 1.1.2
// dj_desc_named
//   struct: a registry's row: a name, and the description it finds. Both are
// borrowed, and must last as long as the row does.
struct dj_desc_named
{
    const char*                name;  // its type's name in C: "dj_arena"
    const struct dj_desc_type* type;
};

// 1.1.3
// dj_desc_registry
//   struct: a registry. Its rows are in the order strcmp gives their names,
// each name once. Set up by d_desc_registry_init or
// d_desc_registry_init_table; a constant one may be written out, its rows in
// order, with no room.
struct dj_desc_registry
{
    const struct dj_desc_named*    rows;      // in order; null when none
    struct dj_desc_named*          room;      // the rows, to write; null: fixed
    uint32_t                       count;     // rows held
    uint32_t                       capacity;  // rows there is room for
    const struct dj_desc_registry* parent;    // looked in for a name not
                                              // here; null: none
};

// 1.2    The library's types
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_of_registry
//   constant: a fixed registry of every type desc describes in this library,
// as it was built (cfg_desc_of.h), by its name in C. Naming it links every
// describer built, so it is a unit of its own, which only a program that
// names it links, or one built with D_CFG_DESC_REGISTRY 2.
extern const struct dj_desc_registry dj_desc_of_registry;

// 1.3    The program's registry
//------------------------------------------------------------------------------
/**
 * @brief The program's registry: static, and ready before the program runs.
 *
 * @return the registry, never null. With D_CFG_DESC_REGISTRY 1 it is empty,
 *         with room for D_CFG_DESC_REGISTRY_TYPES types; with 2 it has
 *         dj_desc_of_registry as its parent too; with 0 it is empty and has
 *         no room.
 */
struct dj_desc_registry*
d_desc_registry(void);

// 1.4    A caller's own
//------------------------------------------------------------------------------
/**
 * @brief Makes an empty registry over an array of the caller's.
 *
 * @param[out] _registry  the registry.
 * @param[out] _room      the rows it may hold; borrowed; may be null when
 *                        _capacity is 0.
 * @param[in]  _capacity  their count.
 * @return D_DESC_REGISTRY_DONE, or INVALID for a null registry, or no room
 *         where _capacity says there is some.
 */
int
d_desc_registry_init(
    struct dj_desc_registry* _registry,
    struct dj_desc_named*    _room,
    uint32_t                 _capacity
);

/**
 * @brief Makes a fixed registry over a table of the caller's, which may be
 *        constant: nothing can be added to it or removed.
 *
 * @param[out] _registry  the registry; empty when the table is refused.
 * @param[in]  _rows      the table, in the order strcmp gives the names, each
 *                        once and each with a type; borrowed.
 * @param[in]  _count     its rows' count.
 * @return D_DESC_REGISTRY_DONE, or INVALID for a null argument or a table
 *         out of order.
 */
int
d_desc_registry_init_table(
    struct dj_desc_registry*    _registry,
    const struct dj_desc_named* _rows,
    uint32_t                    _count
);

/**
 * @brief Gives a registry a parent: what is not in the registry is then
 *        looked for in the parent, and in the parent's.
 *
 * @note A registry's own name hides its parent's, so a program may put a
 *       describer of its own in the place of the library's.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _parent    the parent; borrowed; null for none.
 * @return D_DESC_REGISTRY_DONE, or INVALID for a null registry, or a parent
 *         that has the registry above it, or is it.
 */
int
d_desc_registry_set_parent(
    struct dj_desc_registry*       _registry,
    const struct dj_desc_registry* _parent
);


//==============================================================================
// 2.  REGISTERING
//==============================================================================

/**
 * @brief Puts a type in a registry, to be found by a name.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _name      the name: the type's in C by custom, but any text;
 *                           null for the type's own, which its options go by.
 *                           Borrowed.
 * @param[in]     _type      the type's description; borrowed.
 * @return D_DESC_REGISTRY_DONE; HELD when the name was this type's already;
 *         TAKEN when it is another's; FULL; or INVALID for a null registry
 *         or type, or an empty name.
 */
int
d_desc_registry_add(
    struct dj_desc_registry*   _registry,
    const char*                _name,
    const struct dj_desc_type* _type
);

/**
 * @brief Takes a name out of a registry: a plug-in's type, before the
 *        plug-in goes. A name its parent has too is then found there.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _name      the name the type was registered by.
 * @return D_DESC_REGISTRY_DONE; ABSENT when the registry itself does not
 *         hold it; or INVALID for a null argument or a fixed registry.
 */
int
d_desc_registry_remove(
    struct dj_desc_registry* _registry,
    const char*              _name
);

/**
 * @brief What D_DESC_REGISTER calls in a build without the registry.
 *
 * @return D_DESC_REGISTRY_DONE, with nothing done.
 */
D_INLINE
int
d_desc_registry_none(void)
{
    return (int)D_DESC_REGISTRY_DONE;
}

// 2.1    By the type
//------------------------------------------------------------------------------
// 2.1.1
// D_DESC_REGISTER
//   macro: registers a described type in the program's registry by its name
// in C, as written: D_DESC_REGISTER(dj_arena). Its value is
// d_desc_registry_add's. With D_CFG_DESC_REGISTRY 0 it names nothing, so it
// links no describer, and its value is D_DESC_REGISTRY_DONE.
// A macro, because it makes the name and the description's from one word.
#if D_INTERNAL_DESC_REGISTRY
    #define D_DESC_REGISTER(name)                                              \
        d_desc_registry_add(d_desc_registry(),                                 \
                            #name,                                             \
                            D_DESC_OF(name))
#else
    #define D_DESC_REGISTER(name)  d_desc_registry_none()
#endif

// 2.1.2
// D_DESC_REGISTER_AS
//   macro: D_DESC_REGISTER by another name, a text: for a type whose name
// another has, D_DESC_REGISTER_AS("game.node", node).
// A macro, so that a build without the registry links no describer for it.
#if D_INTERNAL_DESC_REGISTRY
    #define D_DESC_REGISTER_AS(as, name)                                       \
        d_desc_registry_add(d_desc_registry(),                                 \
                            (as),                                              \
                            D_DESC_OF(name))
#else
    #define D_DESC_REGISTER_AS(as, name)  d_desc_registry_none()
#endif


//==============================================================================
// 3.  FINDING
//==============================================================================

// 3.1    By name
//------------------------------------------------------------------------------
/**
 * @brief The description a name finds: the type registered by it, in the
 *        registry or else in the nearest parent that has it; or, where none
 *        is, the type whose own name it is, in the nearest registry that has
 *        one.
 *
 * @note A name two types of one registry have as their own finds neither:
 *       an object described as another type is read past its end.
 *
 * @param[in] _registry  the registry.
 * @param[in] _name      the name.
 * @return the description; null for a name that finds none, or a null
 *         argument.
 */
const struct dj_desc_type*
d_desc_registry_find(
    const struct dj_desc_registry* _registry,
    const char*                    _name
);

/**
 * @brief As d_desc_registry_find, for a name that need not end in a NUL: a
 *        token of a script.
 *
 * @param[in] _registry  the registry.
 * @param[in] _name      the name.
 * @param[in] _length    its length in bytes.
 * @return as d_desc_registry_find.
 */
const struct dj_desc_type*
d_desc_registry_find_text(
    const struct dj_desc_registry* _registry,
    const char*                    _name,
    size_t                         _length
);

// 3.2    Every name
//------------------------------------------------------------------------------
/**
 * @brief The next name in order, of the registry's and its parents': what
 *        lists them all, each once.
 *
 *     each = d_desc_registry_next(registry, NULL);
 *     while (each != NULL)
 *     {
 *         puts(each->name);
 *         each = d_desc_registry_next(registry, each->name);
 *     }
 *
 * @note The start of a name serves as well as a whole one, so the names that
 *       begin with "dj_db_" are the ones that follow it.
 *
 * @param[in] _registry  the registry.
 * @param[in] _after     the name to go on from, which need not be one the
 *                       registry has; null for the first.
 * @return the row of the first name after it; null past the last, or for a
 *         null registry.
 */
const struct dj_desc_named*
d_desc_registry_next(
    const struct dj_desc_registry* _registry,
    const char*                    _after
);

// 3.3    Did you mean
//------------------------------------------------------------------------------
/**
 * @brief The name nearest one that finds nothing, registered or a type's own.
 *
 * @note Nearest as option_env's suggestion is: by edit distance, ASCII case
 *       ignored and a swap of two neighbours counting one, at most 1 for a
 *       name of three characters or fewer and 2 for a longer one, so a
 *       suggestion is a likely typo, never a guess.
 *
 * @param[in] _registry  the registry.
 * @param[in] _name      the name; need not end in a NUL.
 * @param[in] _length    its length in bytes.
 * @return the nearest name; null when none is near, or for a null argument.
 */
const char*
d_desc_registry_suggest(
    const struct dj_desc_registry* _registry,
    const char*                    _name,
    size_t                         _length
);


//==============================================================================
// 4.  DESCRIBING BY NAME
//==============================================================================

/**
 * @brief Describes an object to a stream, by its type's name in the
 *        program's registry, as d_desc_write does (desc_machines.h).
 *
 * @warning The object must be of the type the name finds: nothing can check
 *          that it is.
 *
 * @param[in,out] _os      the stream.
 * @param[in]     _name    the type's name.
 * @param[in]     _object  the object.
 * @param[in]     _style   D_DESC_STYLE_*, or D_DESC_CHOICE_OPTION.
 * @return 0 when written; 1 when the stream failed; -1 for a null argument,
 *         or a name that finds none.
 */
int
d_desc_write_named(
    struct dj_ostream* _os,
    const char*        _name,
    const void*        _object,
    uint32_t           _style
);

/**
 * @brief Describes an object on the standard error stream, by its type's
 *        name in the program's registry: what a debugger calls.
 *
 * @note A name that finds none is said to, with the nearest one, and so is a
 *       null object. With D_CFG_DESC_REGISTRY_SHOW 0 nothing is written.
 * @warning As d_desc_write_named's.
 *
 * @param[in] _name    the type's name.
 * @param[in] _object  the object.
 * @return as d_desc_write_named; -1 too where it is not built.
 */
int
d_desc_show(
    const char* _name,
    const void* _object
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_DESC_REGISTRY_H
