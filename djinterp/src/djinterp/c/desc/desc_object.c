/*******************************************************************************
* djinterp [desc]                                                  desc_object.c
*
*   desc's root in C (T1, DS50 C), declared in desc_object.h: desc's classes,
* each a name and its base's class, and what an object's root says of it: its
* class, whether it is of a class, and the object cast down when it is.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_object.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_object.h"  // corresponding header
// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  CLASSES
//==============================================================================

// dj_desc_object_meta
//   constant: the root's class.
const struct dj_desc_meta dj_desc_object_meta =
{
    "dj_desc_object",
    NULL
};

// dj_desc_language_meta
//   constant: a language's class.
const struct dj_desc_meta dj_desc_language_meta =
{
    "dj_desc_language",
    &dj_desc_object_meta
};

// dj_desc_session_meta
//   constant: a session's class.
const struct dj_desc_meta dj_desc_session_meta =
{
    "dj_desc",
    &dj_desc_object_meta
};

// dj_desc_lexicon_meta
//   constant: a lexicon's class.
const struct dj_desc_meta dj_desc_lexicon_meta =
{
    "dj_desc_lexicon",
    &dj_desc_object_meta
};

// dj_desc_receiver_meta
//   constant: a receiver's class.
const struct dj_desc_meta dj_desc_receiver_meta =
{
    "dj_desc_receiver",
    &dj_desc_object_meta
};

// dj_desc_source_meta
//   constant: a source of live words' class.
const struct dj_desc_meta dj_desc_source_meta =
{
    "dj_desc_source",
    &dj_desc_object_meta
};

// dj_desc_pack_meta
//   constant: a pack's class.
const struct dj_desc_meta dj_desc_pack_meta =
{
    "dj_desc_pack",
    &dj_desc_object_meta
};

/*
d_desc_meta_inherits
  The class, then each base in turn, compared with the other by address: a
class is made once.
*/
int
d_desc_meta_inherits(
    const struct dj_desc_meta* _meta,
    const struct dj_desc_meta* _other
)
{
    // the meta and each it inherits, for the other
    for (const struct dj_desc_meta* meta = _meta;
         ( (meta != NULL) &&
           (_other != NULL) );
         meta = meta->base)
    {
        // found
        if (meta == _other)
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 2.  THE ROOT
//==============================================================================

/*
d_desc_object_meta
  The root's class; NULL for no object.
*/
const struct dj_desc_meta*
d_desc_object_meta(
    const struct dj_desc_object* _object
)
{
    return (_object != NULL) ? _object->meta : NULL;
}

/*
d_desc_object_name
  The class's name, or "" where there is no class or it has no name.
*/
const char*
d_desc_object_name(
    const struct dj_desc_object* _object
)
{
    const struct dj_desc_meta* const meta = d_desc_object_meta(_object);

    return ( (meta != NULL) &&
             (meta->name != NULL) ) ? meta->name : "";
}

/*
d_desc_object_is
  d_desc_meta_inherits of the object's class.
*/
int
d_desc_object_is(
    const struct dj_desc_object* _object,
    const struct dj_desc_meta*   _meta
)
{
    return d_desc_meta_inherits(d_desc_object_meta(_object),
                                _meta);
}

/*
d_desc_object_cast
  The object, its const taken off as strchr takes it, when it is one of the
class; else NULL.
*/
void*
d_desc_object_cast(
    const struct dj_desc_object* _object,
    const struct dj_desc_meta*   _meta
)
{
    return (d_desc_object_is(_object,
                             _meta) != 0) ? (void*)_object : NULL;
}
