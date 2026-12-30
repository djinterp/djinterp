/*******************************************************************************
* djinterp [desc]                                              desc_registry.hpp
*
*   The name registry's C++ face (c/desc/of/desc_registry.h): a described C++
* type, one with units<T>, registered by its type and found by a name, and a
* registration that ends with the object that made it. Where the type is
* known as the program is compiled, describe(object) needs none of this.
*   From C++98. Nothing here allocates but describe_named's std::string.
*
* HOW TO USE
* ----------
*   register_type<route>("route") puts route's description in the program's
* registry, and describe_named("route", &object) finds it there and
* describes the object. DRegistration<route> does the first as it is made
* and undoes it as it is destroyed: a plug-in's, or a test's. A C type the
* library describes is registered by D_DESC_REGISTER, as in C.
*
* OPTIONS
* -------
*   desc.ring and desc.layers, as for describe (desc_units.hpp).
*
* CONFIGURATION
* -------------
*   The C registry's: D_CFG_DESC_REGISTRY and D_CFG_DESC_REGISTRY_TYPES
* (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/desc_registry.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REGISTERING
    -----------
    1.  A type
         1.  register_type
    2.  For an object's life
         1.  DRegistration
2.  BY NAME
    -------
    1.  find_type
    2.  describe_named
*/

#ifndef DJINTERP_DESC_OF_DESC_REGISTRY_HPP
#define DJINTERP_DESC_OF_DESC_REGISTRY_HPP 1

// std
#include <cstddef>  // NULL
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"                  // framework root
#include "../../../c/desc/of/desc_registry.h"  // the registry
#include "../desc_units.hpp"                   // units
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // uint32_t

#if D_CFG_DESC_ENABLED


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  REGISTERING
//==============================================================================

// 1.1    A type
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Registers a type's description, units<T>'s, in a registry.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _name      the name; null for the description's own.
 *                           Borrowed.
 * @return d_desc_registry_add's: D_DESC_REGISTRY_DONE or HELD, or below 0
 *         for a refusal.
 */
template<typename T>
int
register_type(
    struct dj_desc_registry& _registry,
    const char*              _name = NULL
)
{
    return d_desc_registry_add(&_registry,
                               _name,
                               &units<T>::type());
}

/**
 * @brief Registers a type's description, units<T>'s, in the program's
 *        registry; with D_CFG_DESC_REGISTRY 0 it does nothing, and links no
 *        description.
 *
 * @param[in] _name  the name; null for the description's own. Borrowed.
 * @return as with a registry; D_DESC_REGISTRY_DONE where nothing is done.
 */
template<typename T>
int
register_type(
    const char* _name = NULL
)
{
#if D_INTERNAL_DESC_REGISTRY
    return register_type<T>(*d_desc_registry(),
                            _name);
#else
    (void)_name;

    return d_desc_registry_none();
#endif  // D_INTERNAL_DESC_REGISTRY
}

// 1.2    For an object's life
//------------------------------------------------------------------------------
// 1.2.1
// DRegistration
//   class: a type's registration, from the object's making to its end. A name
// that was the type's already stays registered after it, since another
// registered it. It is neither copied nor moved: a name is held once.
template<typename T>
class DRegistration
{
public:
    /**
     * @brief Registers the type in the program's registry.
     *
     * @param[in] _name  the name; null for the description's own. Borrowed.
     */
    explicit DRegistration(
        const char* _name = NULL
    )
        : m_registry(NULL),
          m_name(_name),
          m_status(register_type<T>(_name))
    {
#if D_INTERNAL_DESC_REGISTRY
        m_registry = d_desc_registry();
#endif  // D_INTERNAL_DESC_REGISTRY
    }

    /**
     * @brief Registers the type in a registry.
     *
     * @param[in,out] _registry  the registry; it must outlive the object.
     * @param[in]     _name      the name; null for the description's own.
     *                           Borrowed.
     */
    explicit DRegistration(
        struct dj_desc_registry& _registry,
        const char*              _name = NULL
    )
        : m_registry(&_registry),
          m_name(_name),
          m_status(register_type<T>(_registry,
                                    _name))
    {}

    /**
     * @brief Takes the name out again, where this object put it in.
     */
    ~DRegistration()
    {
        // this object's own registration, and a registry that holds it
        if ( (m_registry != NULL) &&
             (m_status == static_cast<int>(D_DESC_REGISTRY_DONE)) )
        {
            (void)d_desc_registry_remove(m_registry,
                                         (m_name != NULL)
                                             ? m_name
                                             : units<T>::type().name);
        }
    }

    /**
     * @brief What registering did.
     *
     * @return register_type's: D_DESC_REGISTRY_DONE or HELD, or below 0 for
     *         a refusal.
     */
    int
    status() const
    {
        return m_status;
    }

private:
    /**
     * @brief Not copied: declared, and not defined.
     *
     * @param[in] _other  the registration that would be copied.
     */
    DRegistration(
        const DRegistration& _other
    );

    /**
     * @brief Not assigned: declared, and not defined.
     *
     * @param[in] _other  the registration that would be copied.
     * @return *this.
     */
    DRegistration&
    operator=(
        const DRegistration& _other
    );

    struct dj_desc_registry* m_registry;  // null: nothing to undo
    const char*              m_name;
    int                      m_status;
};


//==============================================================================
// 2.  BY NAME
//==============================================================================

// 2.1
/**
 * @brief The description a name finds, as d_desc_registry_find_text.
 *
 * @param[in] _name      the name.
 * @param[in] _registry  the registry; the program's by default.
 * @return the description; null for a name that finds none.
 */
inline
const struct dj_desc_type*
find_type(
    const std::string&             _name,
    const struct dj_desc_registry& _registry = *d_desc_registry()
)
{
    return d_desc_registry_find_text(&_registry,
                                     _name.data(),
                                     _name.size());
}

// 2.2
/**
 * @brief An object's description, by its type's name, as describe gives it.
 *
 * @warning The object must be of the type the name finds: nothing can check
 *          that it is.
 *
 * @param[in] _name      the type's name.
 * @param[in] _object    the object.
 * @param[in] _ring      the ring; D_DESC_RING_OPTION takes desc.ring.
 * @param[in] _layers    the layers; D_DESC_LAYERS_OPTION takes desc.layers.
 * @param[in] _flags     d_desc_units_say's flags, D_DESC_CAPITAL.
 * @param[in] _registry  the registry; the program's by default.
 * @return the description; empty for a name that finds none, a null object,
 *         or where units are not built.
 */
inline
std::string
describe_named(
    const std::string&             _name,
    const void*                    _object,
    uint32_t                       _ring     = D_DESC_RING_OPTION,
    uint32_t                       _layers   = D_DESC_LAYERS_OPTION,
    uint32_t                       _flags    = 0u,
    const struct dj_desc_registry& _registry = *d_desc_registry()
)
{
    const struct dj_desc_type* const type = find_type(_name,
                                                      _registry);
    std::string                      text;

    // a type of the name, and an object to describe as one
    if ( (type != NULL) &&
         (_object != NULL) )
    {
        (void)d_desc_units_say(type,
                               _object,
                               _ring,
                               _layers,
                               _flags,
                               d_internal_desc_put_string,
                               &text);
    }

    return text;
}

NS_END  // desc
NS_END  // djinterp

#endif  // D_CFG_DESC_ENABLED


#endif  // DJINTERP_DESC_OF_DESC_REGISTRY_HPP
