/*******************************************************************************
* djinterp [desc]                                                  desc_object.h
*
*   desc's root in C (T1, DS50 C): dj_desc_object, what every desc object with
* an identity begins with - a language, a session, a lexicon, a receiver, a
* source of live words, a pack - and dj_desc_meta, the class each one is, by
* its name and its base. A pointer to any of them is a pointer to its root, so
* code that takes any desc object takes a struct dj_desc_object*, asks what
* class it is (d_desc_object_meta), whether it is one of a class or of one
* derived from it (d_desc_object_is), and casts it down only when it is
* (d_desc_object_cast): what C++'s DObject and DMeta do, in C. C++'s root
* derives from this one: DMeta is dj_desc_meta, and DObject's class is based
* on dj_desc_object's (desc_object.hpp).
*
*   Values are not objects, in C as in C++: an entry, a term, a construction,
* a set of features is data, and has no root.
*
* HOW TO USE
* ----------
*   A class is a dj_desc_meta, static and made once: its name, and its base's
* class. desc's are the root's, dj_desc_object_meta, and those based on it:
* dj_desc_language_meta, dj_desc_session_meta, dj_desc_lexicon_meta,
* dj_desc_receiver_meta, dj_desc_source_meta and dj_desc_pack_meta. A
* language's own class is based on the language's (English's,
* dj_desc_en_meta), and a variant's on its language's, as C++'s DEnglish and
* DBritishEnglish are.
*   desc makes the root of what it makes (d_desc_new, d_desc_lexicon_new, a
* pack loaded), and a language's data carries its own. A receiver or a source
* a program makes starts from D_DESC_RECEIVER_INIT or D_DESC_SOURCE_INIT, or
* sets its root's meta itself; one left zero has no class, and is of none.
*     const struct dj_desc_object* o = D_DESC_ROOT(session);
*     if (d_desc_object_is(o, &dj_desc_session_meta)) ...
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_object.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CLASSES
    -------
    1.  The class
    2.  desc's classes
    3.  Bases
2.  THE ROOT
    --------
    1.  The root
    2.  What an object is
    3.  Casting down
*/

#ifndef DJINTERP_C_DESC_OBJECT_H
#define DJINTERP_C_DESC_OBJECT_H 1

// djinterp
#include "../djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CLASSES
//==============================================================================

// 1.1    The class
//------------------------------------------------------------------------------
// dj_desc_meta
//   struct: a class of desc's objects: its name, and its base's class; NULL
// for the root's, which has no base.
struct dj_desc_meta
{
    const char*                name;  // "dj_desc", "dj_desc_en"
    const struct dj_desc_meta* base;  // its base's; NULL for the root's
};

// 1.2    desc's classes
//------------------------------------------------------------------------------
// dj_desc_object_meta
//   constant: the root's class, "dj_desc_object", which has no base.
extern const struct dj_desc_meta dj_desc_object_meta;

// dj_desc_language_meta
//   constant: a language's class, "dj_desc_language", based on the root's.
extern const struct dj_desc_meta dj_desc_language_meta;

// dj_desc_session_meta
//   constant: a session's class, "dj_desc", based on the root's.
extern const struct dj_desc_meta dj_desc_session_meta;

// dj_desc_lexicon_meta
//   constant: a lexicon's class, "dj_desc_lexicon", based on the root's.
extern const struct dj_desc_meta dj_desc_lexicon_meta;

// dj_desc_receiver_meta
//   constant: a receiver's class, "dj_desc_receiver", based on the root's.
extern const struct dj_desc_meta dj_desc_receiver_meta;

// dj_desc_source_meta
//   constant: a source of live words' class, "dj_desc_source", based on the
// root's.
extern const struct dj_desc_meta dj_desc_source_meta;

// dj_desc_pack_meta
//   constant: a pack's class, "dj_desc_pack", based on the root's.
extern const struct dj_desc_meta dj_desc_pack_meta;

// 1.3    Bases
//------------------------------------------------------------------------------
/**
 * @brief Whether a class is another, or derives from it.
 *
 * @param[in] _meta   the class.
 * @param[in] _other  the class it may be or derive from.
 * @return 1 when it is or does; 0 when not, or for a NULL class.
 */
int
d_desc_meta_inherits(
    const struct dj_desc_meta* _meta,
    const struct dj_desc_meta* _other
);


//==============================================================================
// 2.  THE ROOT
//==============================================================================

// 2.1    The root
//------------------------------------------------------------------------------
// dj_desc_object
//   struct: the root, the first member of every desc object with an identity,
// so that a pointer to the object is a pointer to it: the object's class.
struct dj_desc_object
{
    const struct dj_desc_meta* meta;  // its class; NULL for none
};

// D_DESC_OBJECT_INIT
//   macro: a root's initialiser: the class _meta points to.
// A macro, so that it can initialise a static object.
#define D_DESC_OBJECT_INIT(_meta)  { (_meta) }

// D_DESC_ROOT
//   macro: a pointer to any desc object with an identity, as a pointer to its
// root, const. The object's root is its first member.
// A macro, so that it takes the pointer of any desc object, whatever its type.
#define D_DESC_ROOT(_object)                                                   \
    ((const struct dj_desc_object*)(const void*)(_object))

// 2.2    What an object is
//------------------------------------------------------------------------------
/**
 * @brief An object's class.
 *
 * @param[in] _object  the object's root.
 * @return its class; NULL for no object, or one made with no class.
 */
const struct dj_desc_meta*
d_desc_object_meta(
    const struct dj_desc_object* _object
);

/**
 * @brief The name of an object's class.
 *
 * @param[in] _object  the object's root.
 * @return its class's name; "" for no object, or one with no class.
 */
const char*
d_desc_object_name(
    const struct dj_desc_object* _object
);

/**
 * @brief Whether an object is of a class, or of one derived from it.
 *
 * @param[in] _object  the object's root.
 * @param[in] _meta    the class.
 * @return 1 when it is; 0 when not, for no object, or for one with no class.
 */
int
d_desc_object_is(
    const struct dj_desc_object* _object,
    const struct dj_desc_meta*   _meta
);

// 2.3    Casting down
//------------------------------------------------------------------------------
/**
 * @brief An object as one of a class, when it is one: what C++'s object_cast
 *        does, in C.
 *
 * @note As strchr does, it takes a const object and gives a pointer that is
 *       not; the caller keeps it const where the object is.
 *
 * @param[in] _object  the object's root.
 * @param[in] _meta    the class.
 * @return the object, to be taken as the class's struct; NULL when it is not
 *         one (d_desc_object_is).
 */
void*
d_desc_object_cast(
    const struct dj_desc_object* _object,
    const struct dj_desc_meta*   _meta
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OBJECT_H
