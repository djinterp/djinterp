/*******************************************************************************
* djinterp [desc]                                                desc_registry.c
*
*   The name registry: rows in name order, found by halving; a parent, looked
* in for what a registry does not hold; and the program's registry, with the
* library's types above it in a build that finds every one. Describing by
* name is d_desc_write's work (desc_machines.h), once the name is found.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/desc_registry.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/desc_registry.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // FILE, fflush, fwrite, stderr
#include <string.h>  // memcmp, memmove, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/desc/desc_machines.h"    // d_desc_write
#include "../../../../../inc/djinterp/c/text/text_distance.h"  // d_text_distance
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write_cstr
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // struct dj_pack_sink
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  ROWS
//==============================================================================

/**
 * @brief Compares a counted name with a row's as strcmp would, were the first
 *        ended by a NUL.
 *
 * @param[in] _name    the counted name.
 * @param[in] _length  its length.
 * @param[in] _other   the row's name.
 * @return below 0, 0 or above 0, as _name comes before _other, is it, or
 *         comes after it.
 */
static
int
d_internal_desc_registry_compare(
    const char* _name,
    size_t      _length,
    const char* _other
)
{
    const size_t other = strlen(_other);
    const int    order = memcmp(_name,
                                _other,
                                (_length < other) ? _length : other);

    // one begins with the other: the shorter comes first
    if (order == 0)
    {
        return (_length > other) - (_length < other);
    }

    return order;
}

/**
 * @brief Where a name is in a registry's own rows, or would be.
 *
 * @param[in]  _registry  the registry.
 * @param[in]  _name      the name.
 * @param[in]  _length    its length.
 * @param[out] _held      set to 1 when the row there has the name; else 0.
 * @return the place of the first row whose name is not before it.
 */
static
uint32_t
d_internal_desc_registry_place(
    const struct dj_desc_registry* _registry,
    const char*                    _name,
    size_t                         _length,
    int*                           _held
)
{
    uint32_t low  = 0u;
    uint32_t high = _registry->count;

    *_held = 0;

    // the rows it may be among, halved until none are left
    while (low < high)
    {
        const uint32_t middle = low + ((high - low) / 2u);
        const int      order  =
            d_internal_desc_registry_compare(_name,
                                             _length,
                                             _registry->rows[middle].name);

        // found: names are held once, so this is the only one
        if (order == 0)
        {
            *_held = 1;

            return middle;
        }

        // after the middle row, or before it
        if (order > 0)
        {
            low = middle + 1u;
        }
        else
        {
            high = middle;
        }
    }

    return low;
}

/**
 * @brief The type whose own name a name is, in one registry's rows.
 *
 * @param[in]  _registry  the registry.
 * @param[in]  _name      the name.
 * @param[in]  _length    its length.
 * @param[out] _types     set to how many types have it: 0, 1, or 2 for more
 *                        than one.
 * @return the first such type; null for none.
 */
static
const struct dj_desc_type*
d_internal_desc_registry_own(
    const struct dj_desc_registry* _registry,
    const char*                    _name,
    size_t                         _length,
    uint32_t*                      _types
)
{
    const struct dj_desc_type* found = NULL;

    *_types = 0u;

    // each row, to a second type of the name: a type may have several rows
    for (uint32_t index = 0u; index < _registry->count; ++index)
    {
        const struct dj_desc_type* const type = _registry->rows[index].type;

        // another type, whose own name this is
        if ( (type != NULL)        &&
             (type != found)       &&
             (type->name != NULL)  &&
             (d_internal_desc_registry_compare(_name,
                                               _length,
                                               type->name) == 0) )
        {
            // a second: the name is neither's alone
            if (found != NULL)
            {
                *_types = 2u;

                return found;
            }

            found   = type;
            *_types = 1u;
        }
    }

    return found;
}


//==============================================================================
// 2.  REGISTRIES
//==============================================================================

#if D_INTERNAL_DESC_REGISTRY
// dj_internal_desc_registry_room
//   variable: the program's registry's rows.
static struct dj_desc_named
    dj_internal_desc_registry_room[D_CFG_DESC_REGISTRY_TYPES];
#endif  // D_INTERNAL_DESC_REGISTRY

// dj_internal_desc_registry
//   variable: the program's registry, with the library's types above it where
// the build finds every one, and with no room where it finds none.
static struct dj_desc_registry dj_internal_desc_registry =
{
#if D_INTERNAL_DESC_REGISTRY
    dj_internal_desc_registry_room,
    dj_internal_desc_registry_room,
    0u,
    (uint32_t)D_CFG_DESC_REGISTRY_TYPES,
#else
    NULL,
    NULL,
    0u,
    0u,
#endif  // D_INTERNAL_DESC_REGISTRY
#if (D_INTERNAL_DESC_REGISTRY == 2)
    &dj_desc_of_registry
#else
    NULL
#endif  // D_INTERNAL_DESC_REGISTRY == 2
};

/*
d_desc_registry
  A static object, so no first call can race another.
*/
struct dj_desc_registry*
d_desc_registry(void)
{
    return &dj_internal_desc_registry;
}

/*
d_desc_registry_init
  No rows yet, in the caller's array.
*/
int
d_desc_registry_init(
    struct dj_desc_registry* _registry,
    struct dj_desc_named*    _room,
    uint32_t                 _capacity
)
{
    // a registry, and room where some is said to be, are needed
    if ( (_registry == NULL) ||
         ( (_room == NULL) &&
           (_capacity != 0u) ) )
    {
        return (int)D_DESC_REGISTRY_INVALID;
    }

    _registry->rows     = _room;
    _registry->room     = _room;
    _registry->count    = 0u;
    _registry->capacity = _capacity;
    _registry->parent   = NULL;

    return (int)D_DESC_REGISTRY_DONE;
}

/*
d_desc_registry_init_table
  Finding halves the rows, so a table out of order would hide some of its
names; it is refused instead, before the registry is given it.
*/
int
d_desc_registry_init_table(
    struct dj_desc_registry*    _registry,
    const struct dj_desc_named* _rows,
    uint32_t                    _count
)
{
    // empty, unless the table is taken
    if (d_desc_registry_init(_registry,
                             NULL,
                             0u) != (int)D_DESC_REGISTRY_DONE)
    {
        return (int)D_DESC_REGISTRY_INVALID;
    }

    // no table, unless it is an empty one
    if ( (_rows == NULL) &&
         (_count != 0u) )
    {
        return (int)D_DESC_REGISTRY_INVALID;
    }

    // each row: a name, a type, and a place after the row before
    for (uint32_t index = 0u; index < _count; ++index)
    {
        if ( (_rows[index].name == NULL)     ||
             (_rows[index].name[0] == '\0')  ||
             (_rows[index].type == NULL)     ||
             ( (index != 0u) &&
               (strcmp(_rows[index - 1u].name,
                       _rows[index].name) >= 0) ) )
        {
            return (int)D_DESC_REGISTRY_INVALID;
        }
    }

    _registry->rows  = _rows;
    _registry->count = _count;

    return (int)D_DESC_REGISTRY_DONE;
}

/*
d_desc_registry_set_parent
  A registry above itself would be looked in for ever, so the parent's own
parents are followed first.
*/
int
d_desc_registry_set_parent(
    struct dj_desc_registry*       _registry,
    const struct dj_desc_registry* _parent
)
{
    // no registry to give one to
    if (_registry == NULL)
    {
        return (int)D_DESC_REGISTRY_INVALID;
    }

    // the parent and each above it: not the registry itself
    for (const struct dj_desc_registry* at = _parent;
         at != NULL;
         at = at->parent)
    {
        if (at == _registry)
        {
            return (int)D_DESC_REGISTRY_INVALID;
        }
    }

    _registry->parent = _parent;

    return (int)D_DESC_REGISTRY_DONE;
}


//==============================================================================
// 3.  REGISTERING
//==============================================================================

/*
d_desc_registry_add
  The rows after the name's place move up one, so the rows stay in order.
*/
int
d_desc_registry_add(
    struct dj_desc_registry*   _registry,
    const char*                _name,
    const struct dj_desc_type* _type
)
{
    const char* const name = ( (_name == NULL) &&
                               (_type != NULL) ) ? _type->name : _name;
    int               held = 0;

    // a registry, a type and a name are all needed
    if ( (_registry == NULL)  ||
         (_type == NULL)      ||
         (name == NULL)       ||
         (name[0] == '\0') )
    {
        return (int)D_DESC_REGISTRY_INVALID;
    }

    const uint32_t place = d_internal_desc_registry_place(_registry,
                                                          name,
                                                          strlen(name),
                                                          &held);

    // the name is held: by this type, or by another
    if (held != 0)
    {
        return (_registry->rows[place].type == _type)
                   ? (int)D_DESC_REGISTRY_HELD
                   : (int)D_DESC_REGISTRY_TAKEN;
    }

    // no room for another row
    if ( (_registry->room == NULL) ||
         (_registry->count >= _registry->capacity) )
    {
        return (int)D_DESC_REGISTRY_FULL;
    }

    memmove(&_registry->room[place + 1u],
            &_registry->room[place],
            (size_t)(_registry->count - place) * sizeof(_registry->room[0]));
    _registry->room[place].name = name;
    _registry->room[place].type = _type;
    ++_registry->count;

    return (int)D_DESC_REGISTRY_DONE;
}

/*
d_desc_registry_remove
  The rows after it move down one.
*/
int
d_desc_registry_remove(
    struct dj_desc_registry* _registry,
    const char*              _name
)
{
    int held = 0;

    // a registry that can be written, and a name
    if ( (_registry == NULL)        ||
         (_registry->room == NULL)  ||
         (_name == NULL) )
    {
        return (int)D_DESC_REGISTRY_INVALID;
    }

    const uint32_t place = d_internal_desc_registry_place(_registry,
                                                          _name,
                                                          strlen(_name),
                                                          &held);

    // not here, whatever its parents hold
    if (held == 0)
    {
        return (int)D_DESC_REGISTRY_ABSENT;
    }

    --_registry->count;
    memmove(&_registry->room[place],
            &_registry->room[place + 1u],
            (size_t)(_registry->count - place) * sizeof(_registry->room[0]));

    return (int)D_DESC_REGISTRY_DONE;
}


//==============================================================================
// 4.  FINDING
//==============================================================================

/*
d_desc_registry_find
  The counted form's, with the name's length counted here.
*/
const struct dj_desc_type*
d_desc_registry_find(
    const struct dj_desc_registry* _registry,
    const char*                    _name
)
{
    return (_name != NULL) ? d_desc_registry_find_text(_registry,
                                                       _name,
                                                       strlen(_name))
                           : NULL;
}

/*
d_desc_registry_find_text
  The names registered come first, all the way up, so that a type's own name
never stands in the way of another's registered one.
*/
const struct dj_desc_type*
d_desc_registry_find_text(
    const struct dj_desc_registry* _registry,
    const char*                    _name,
    size_t                         _length
)
{
    int      held  = 0;
    uint32_t types = 0u;

    // no name
    if (_name == NULL)
    {
        return NULL;
    }

    // each registry, from this one up: the name as registered
    for (const struct dj_desc_registry* at = _registry;
         at != NULL;
         at = at->parent)
    {
        const uint32_t place = d_internal_desc_registry_place(at,
                                                              _name,
                                                              _length,
                                                              &held);

        // the nearest that holds it
        if (held != 0)
        {
            return at->rows[place].type;
        }
    }

    // each again: the name as a type's own
    for (const struct dj_desc_registry* at = _registry;
         at != NULL;
         at = at->parent)
    {
        const struct dj_desc_type* const found =
            d_internal_desc_registry_own(at,
                                         _name,
                                         _length,
                                         &types);

        // the nearest with a type of the name: that type, or none of several
        if (types != 0u)
        {
            return (types == 1u) ? found : NULL;
        }
    }

    return NULL;
}

/*
d_desc_registry_next
  The first name after the one given in each registry, and of those the first
in order; the nearest registry's where two have it.
*/
const struct dj_desc_named*
d_desc_registry_next(
    const struct dj_desc_registry* _registry,
    const char*                    _after
)
{
    const struct dj_desc_named* first = NULL;

    // each registry, from this one up
    for (const struct dj_desc_registry* at = _registry;
         at != NULL;
         at = at->parent)
    {
        int      held  = 0;
        uint32_t place = (_after != NULL)
                             ? d_internal_desc_registry_place(at,
                                                              _after,
                                                              strlen(_after),
                                                              &held)
                             : 0u;

        place += (uint32_t)held;

        // a row there, before the nearer registries' in order
        if ( (place < at->count) &&
             ( (first == NULL) ||
               (strcmp(at->rows[place].name,
                       first->name) < 0) ) )
        {
            first = &at->rows[place];
        }
    }

    return first;
}

/**
 * @brief Keeps the nearer of two names to one that finds nothing.
 *
 * @param[in]     _name    the name that finds nothing.
 * @param[in]     _length  its length.
 * @param[in]     _other   a name that finds something; null for none.
 * @param[in,out] _best    the nearest so far; null for none yet.
 * @param[in,out] _most    how far it may be; how far it is, once there is one.
 */
static
void
d_internal_desc_registry_nearer(
    const char*  _name,
    size_t       _length,
    const char*  _other,
    const char** _best,
    size_t*      _most
)
{
    // a type without a name of its own
    if (_other == NULL)
    {
        return;
    }

    const size_t distance = d_text_distance(_name,
                                            _length,
                                            _other,
                                            strlen(_other),
                                            D_TEXT_DISTANCE_FOLD_CASE,
                                            *_most);

    // as near as is wanted, and nearer than any before it
    if ( (distance <= *_most) &&
         ( (*_best == NULL) ||
           (distance < *_most) ) )
    {
        *_best = _other;
        *_most = distance;
    }

    return;
}

/*
d_desc_registry_suggest
  Every row's two names, the nearest registry's first, so that of two names
as near the first in that order is the one said.
*/
const char*
d_desc_registry_suggest(
    const struct dj_desc_registry* _registry,
    const char*                    _name,
    size_t                         _length
)
{
    const char* best = NULL;
    size_t      most = (_length <= 3u) ? 1u : 2u;

    // no name to be near to
    if ( (_name == NULL) ||
         (_length == 0u) )
    {
        return NULL;
    }

    // each registry, from this one up
    for (const struct dj_desc_registry* at = _registry;
         at != NULL;
         at = at->parent)
    {
        // each row: the name it is registered by, then its type's own
        for (uint32_t index = 0u; index < at->count; ++index)
        {
            const struct dj_desc_named* const row = &at->rows[index];

            d_internal_desc_registry_nearer(_name,
                                            _length,
                                            row->name,
                                            &best,
                                            &most);
            d_internal_desc_registry_nearer(_name,
                                            _length,
                                            (row->type != NULL)
                                                ? row->type->name
                                                : NULL,
                                            &best,
                                            &most);
        }
    }

    return best;
}


//==============================================================================
// 5.  DESCRIBING BY NAME
//==============================================================================

/*
d_desc_write_named
  d_desc_write refuses a null description, so a name that finds none is
refused there with the other null arguments.
*/
int
d_desc_write_named(
    struct dj_ostream* _os,
    const char*        _name,
    const void*        _object,
    uint32_t           _style
)
{
    return d_desc_write(_os,
                        d_desc_registry_find(&dj_internal_desc_registry,
                                             _name),
                        _object,
                        _style);
}

#if ( (D_CFG_DESC_REGISTRY_SHOW) &&                                            \
      (D_INTERNAL_DESC_REGISTRY) )
/**
 * @brief The write of a stream over a FILE*: ostream_file.h's would bring
 *        filesys with it, to open files that this one never does.
 *
 * @param[in] _context  the FILE*.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return how many were taken.
 */
static
size_t
d_internal_desc_show_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    return fwrite(_data,
                  1u,
                  _size,
                  (FILE*)_context);
}

/**
 * @brief Says why nothing was shown: no object, or no type of the name.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _name  the name; may be null.
 * @param[in]     _type  what it found; null for none.
 */
static
void
d_internal_desc_show_why(
    struct dj_ostream*         _os,
    const char*                _name,
    const struct dj_desc_type* _type
)
{
    const char* const name  = (_name != NULL) ? _name : "";
    const char* const meant =
        d_desc_registry_suggest(&dj_internal_desc_registry,
                                name,
                                strlen(name));

    // the type is known, so it is the object that is missing
    if (_type != NULL)
    {
        (void)d_ostream_write_cstr(_os,
                                   "a null ");
        (void)d_ostream_write_cstr(_os,
                                   name);
        (void)d_ostream_write_char(_os,
                                   '\n');

        return;
    }

    (void)d_ostream_write_cstr(_os,
                               "nothing is registered by the name \"");
    (void)d_ostream_write_cstr(_os,
                               name);
    (void)d_ostream_write_cstr(_os,
                               "\"");

    // a name it may have been
    if (meant != NULL)
    {
        (void)d_ostream_write_cstr(_os,
                                   "; did you mean \"");
        (void)d_ostream_write_cstr(_os,
                                   meant);
        (void)d_ostream_write_cstr(_os,
                                   "\"?");
    }

    (void)d_ostream_write_char(_os,
                               '\n');

    return;
}
#endif  // D_CFG_DESC_REGISTRY_SHOW && D_INTERNAL_DESC_REGISTRY

/*
d_desc_show
  A stream over stderr, with a buffer so that a description reaches it in few
writes, and flushed so that it is whole before the debugger's prompt.
*/
int
d_desc_show(
    const char* _name,
    const void* _object
)
{
#if ( (D_CFG_DESC_REGISTRY_SHOW) &&                                            \
      (D_INTERNAL_DESC_REGISTRY) )
    struct dj_ostream                os        = { 0 };
    char                             room[256] = { 0 };
    const struct dj_pack_sink        sink      = { d_internal_desc_show_write,
                                                   stderr };
    const struct dj_desc_type* const type      =
        d_desc_registry_find(&dj_internal_desc_registry,
                             _name);
    int                              result    = -1;

    (void)d_ostream_init(&os,
                         sink,
                         NULL,
                         0);
    (void)d_ostream_set_buffer(&os,
                               room,
                               sizeof(room));

    // both found: the object, as desc's options say for its type
    if ( (type != NULL) &&
         (_object != NULL) )
    {
        result = d_desc_write(&os,
                              type,
                              _object,
                              D_DESC_CHOICE_OPTION);
    }
    else
    {
        d_internal_desc_show_why(&os,
                                 _name,
                                 type);
    }

    const int written = ( (d_ostream_close(&os) != 0) &&
                          (fflush(stderr) == 0) );

    return ( (result == 0) &&
             (written == 0) ) ? 1 : result;
#else
    (void)_name;
    (void)_object;

    return -1;
#endif  // D_CFG_DESC_REGISTRY_SHOW && D_INTERNAL_DESC_REGISTRY
}
