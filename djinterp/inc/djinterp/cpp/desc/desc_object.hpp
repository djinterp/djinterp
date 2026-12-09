/*******************************************************************************
* djinterp [cpp][desc]                                           desc_object.hpp
*
*   desc's root in C++: DObject, the one base of every C++ object of desc's
* that has an identity - a language, a session, a lexicon, a receiver, a source
* of live words - and DMeta, the class each one is, by name and base, which
* object_cast reads to cast down without RTTI. Like Qt's QObject, a class says
* what it is with one macro (D_DESC_OBJECT); unlike it, the root owns nothing
* and signals nothing: a desc object's lifetime is the one its C core states
* ("the session must outlive it").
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
* one, and object->meta().name names its class.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None. C++98 or later.
*
*
* path:      /inc/djinterp/cpp/desc/desc_object.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.08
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
#include "./desc_common.hpp"  // NS_DESC, D_NULLPTR


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  WHAT A CLASS IS
//==============================================================================

// 1.1    DMeta
//------------------------------------------------------------------------------
// DMeta
//   struct: a class: its name and its base's DMeta (NULL for DObject's). One
// for each class, made the first time it is asked for.
struct DMeta
{
    const char*  name;
    const DMeta* base;

    // inherits
    //   function: whether this class is _other or derives from it.
    bool
    inherits(
        const DMeta& _other
    ) const D_NOEXCEPT
    {
        const DMeta* m;

        for (m = this; m != D_NULLPTR; m = m->base)
        {
            if (m == &_other)
            {
                return true;
            }
        }

        return false;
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
        static const ::djinterp::desc::DMeta meta =                           \
        {                                                                     \
            #_class, &_base::static_meta()                                    \
        };                                                                    \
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
    virtual ~DObject()
    {}

    static const DMeta&
    static_meta()
    {
        static const DMeta meta = { "DObject", D_NULLPTR };

        return meta;
    }

    // meta, class_name, is
    //   functions: the class the object is; its name; and whether it is a
    // T or derives from one.
    virtual const DMeta&
    meta() const
    {
        return static_meta();
    }

    const char* class_name() const
    {
        return meta().name;
    }

    template<typename T>
    bool
    is() const
    {
        return meta().inherits(T::static_meta());
    }

    // summary
    //   function: the object in words, for a log or a test: its class's
    // name, and what a derived class adds ("DSession en").
    virtual std::string
    summary() const
    {
        return std::string(class_name());
    }

protected:
    DObject()
    {}

private:
    D_DELETED_FN(DObject(const DObject&))
    D_DELETED_FN(DObject& operator=(const DObject&))
};

// 2.2    object_cast
//------------------------------------------------------------------------------
// object_cast
//   function: the object as a T, when it is one; NULL when it is not, or is
// NULL. It casts by the objects' DMeta, not RTTI.
template<typename T>
T*
object_cast(
    DObject* _object
) D_NOEXCEPT
{
    return ( (_object != D_NULLPTR) &&
             _object->meta().inherits(T::static_meta()) )
               ? static_cast<T*>(_object)
               : D_NULLPTR;
}

template<typename T>
const T*
object_cast(
    const DObject* _object
) D_NOEXCEPT
{
    return ( (_object != D_NULLPTR) &&
             _object->meta().inherits(T::static_meta()) )
               ? static_cast<const T*>(_object)
               : D_NULLPTR;
}


NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_OBJECT_HPP
