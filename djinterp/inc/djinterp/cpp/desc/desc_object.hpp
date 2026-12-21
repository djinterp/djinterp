/*******************************************************************************
* djinterp [desc]                                                desc_object.hpp
*
*   desc's root in C++: DObject, the one base of every C++ object of desc's
* that has an identity - a language, a session, a lexicon, a receiver, a source
* of live words, a pack - and DMeta, the class each one is, by name and base,
* which object_cast reads to cast down without RTTI. Like Qt's QObject, a class
* says what it is with one macro (D_DESC_OBJECT); unlike it, the root owns
* nothing and signals nothing: a desc object's lifetime is the one its C core
* states ("the session must outlive it").
*   It derives from C's root (desc_object.h, T1, DS50 C): DMeta derives from
* C's dj_desc_meta, DObject's class is based on C's root's,
* dj_desc_object_meta, and whether a class is or derives from another is C's
* d_desc_meta_inherits. What C++ adds is what C cannot say: each class's DMeta
* declared by its class, meta() virtual, and the casts typed by templates.
* The C object a C++ one holds (core()) carries C's root too, its class C's.
*
*   Values are not objects. An entry, a term, a construction, a set of features
* is a view over C data, copied freely, and none of them derives from DObject:
* what a word is, a language's grammar says, as data, and no class hierarchy of
* nouns and verbs stands beside it. The hierarchy is one level deep, two at most
* (DLanguage, DEnglish, DBritishEnglish).
*
* HOW TO USE
* ----------
*   A class derives from DObject (or a class that does) and opens with
* D_DESC_OBJECT(DClass, DBase), which declares its DMeta; then
* object_cast<DClass>(pointer) is the object as a DClass, or NULL when it is not
* one, and object->meta().name names its class. DObject::static_meta().base is
* C's root's class.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_object.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A CLASS IS
    ---------------
    1.  DMeta
    2.  D_DESC_OBJECT
2.  THE ROOT
    --------
    1.  DObject
    2.  object_cast
*/

#ifndef DJINTERP_DESC_OBJECT_HPP
#define DJINTERP_DESC_OBJECT_HPP 1

// std
#include <string>  // std::string
// djinterp
#include "./desc_common.hpp"                  // NS_DESC, D_NULLPTR
#include "../../c/desc/desc_object.h"         // C's root


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  WHAT A CLASS IS
//==============================================================================

// 1.1    DMeta
//------------------------------------------------------------------------------
// DMeta
//   struct: a class: C's dj_desc_meta, derived, its name and its base's class
// (C's root's for DObject's). One for each class, made the first time it is
// asked for.
struct DMeta : public ::dj_desc_meta
{
    /**
     * @brief A class: its name, and its base's class.
     *
     * @param[in] _name  the class's name, static.
     * @param[in] _base  its base's class; C's root's for DObject's.
     */
    DMeta(
        const char*           _name,
        const ::dj_desc_meta* _base
    ) D_NOEXCEPT
    {
        name = _name;
        base = _base;
    }

    /**
     * @brief Whether this class is _other, C's or C++'s, or derives from it
     *        (d_desc_meta_inherits).
     *
     * @param[in] _other  the class.
     * @return true when it is, or derives from it.
     */
    bool
    inherits(
        const ::dj_desc_meta& _other
    ) const D_NOEXCEPT
    {
        return ::d_desc_meta_inherits(this,
                                      &_other) != 0;
    }
};

// 1.2    D_DESC_OBJECT
//------------------------------------------------------------------------------
// D_DESC_OBJECT
//   macro: what a class of desc's objects opens with: its DMeta
// (static_meta) and meta, which says it. It leaves the class's members
// after it private.
#define D_DESC_OBJECT(_class, _base)                                          \
public:                                                                       \
    static const ::djinterp::desc::DMeta&                                     \
    static_meta()                                                             \
    {                                                                         \
        static const ::djinterp::desc::DMeta meta(#_class,                    \
                                                  &_base::static_meta());     \
                                                                              \
        return meta;                                                          \
    }                                                                         \
                                                                              \
    const ::djinterp::desc::DMeta&                                            \
    meta() const D_OVERRIDE                                                   \
    {                                                                         \
        return static_meta();                                                 \
    }                                                                         \
                                                                              \
private:


//==============================================================================
// 2.  THE ROOT
//==============================================================================

// 2.1    DObject
//------------------------------------------------------------------------------
// DObject
//   class: the root. It is not copied, since what derives from it is a
// thing with an identity that C holds pointers to; a derived class may
// move, where it says so.
class DObject
{
public:
    /**
     * @brief Frees what a derived class holds; the root holds nothing.
     */
    virtual ~DObject()
    {}

    /**
     * @brief The root's class, DObject, whose base is C's root,
     *        dj_desc_object_meta.
     *
     * @return the DMeta, made the first time it is asked for.
     */
    static const DMeta&
    static_meta()
    {
        static const DMeta meta("DObject",
                                &::dj_desc_object_meta);

        return meta;
    }

    /**
     * @brief The class the object is.
     *
     * @return its DMeta.
     */
    virtual const DMeta&
    meta() const
    {
        return static_meta();
    }

    /**
     * @brief The name of the class the object is.
     *
     * @return the name, static.
     */
    const char* class_name() const
    {
        return meta().name;
    }

    /**
     * @brief Whether the object is a T, or derives from one.
     *
     * @return true when it is.
     */
    template<typename T>
    bool
    is() const
    {
        return meta().inherits(T::static_meta());
    }

    /**
     * @brief The object in words, for a log or a test: its class's name, and
     *        what a derived class adds ("DSession en").
     *
     * @return the words.
     */
    virtual std::string
    summary() const
    {
        return std::string(class_name());
    }

protected:
    /**
     * @brief The root of a derived object.
     */
    DObject()
    {}

private:
    D_DELETED_FN(DObject(const DObject&))
    D_DELETED_FN(DObject& operator=(const DObject&))
};

// 2.2    object_cast
//------------------------------------------------------------------------------
/**
 * @brief The object as a T, when it is one, by the objects' DMeta, not RTTI.
 *
 * @param[out] _object  the object; may be NULL.
 * @return the object as a T; NULL when it is not one, or is NULL.
 */
template<typename T>
T*
object_cast(
    DObject* _object
) D_NOEXCEPT
{
    return ( (_object != D_NULLPTR) &&
             (_object->meta().inherits(T::static_meta())) )
               ? static_cast<T*>(_object)
               : D_NULLPTR;
}

/**
 * @brief The object as a const T, when it is one, by the objects' DMeta, not
 *        RTTI.
 *
 * @param[in] _object  the object; may be NULL.
 * @return the object as a T; NULL when it is not one, or is NULL.
 */
template<typename T>
const T*
object_cast(
    const DObject* _object
) D_NOEXCEPT
{
    return ( (_object != D_NULLPTR) &&
             (_object->meta().inherits(T::static_meta())) )
               ? static_cast<const T*>(_object)
               : D_NULLPTR;
}

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_OBJECT_HPP
