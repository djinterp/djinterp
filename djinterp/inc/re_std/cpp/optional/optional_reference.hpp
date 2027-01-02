/*******************************************************************************
* djinterp [re_std]                                       optional_reference.hpp
*
* optional<T&>, which refers to an object or to nothing:
*   A pointer that says what it is for, with an optional's interface: what a
* search gives that may find nothing, map::lookup for one.
*
*   IT REFERS TO ANOTHER OBJECT WHEN IT IS ASSIGNED. `o = x` has o refer to x,
* and leaves alone what o referred to before; the same as for two pointers. To
* write to the object, write to *o.
*
*   CONST IS THE POINTER'S, not the object's: *o of a const optional<int&> is an
* int& that can be written to. For one that cannot, optional<const int&>.
*
*   WHAT WOULD BE LEFT BEHIND IS REFUSED: optional<const std::string&> cannot be
* made of "text", as the string made of it would be gone at once.
*
*   std's is C++26's (P2988); this one is there from C++11, and copied like a
* pointer.
*
* HOW TO USE
* ----------
*   Included by optional.hpp: include this header, or re_std's <optional>, for
* re_std::optional<T&>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/optional/optional_reference.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IT IS MADE OF
    ------------------
2.  OPTIONAL, OF A REFERENCE
    ------------------------
*/

#ifndef RE_STD_OPTIONAL_REFERENCE_HPP
#define RE_STD_OPTIONAL_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"            // invoke
#include "../iterator/pointer_iterator.hpp"    // pointer_iterator
#include "../memory/addressof.hpp"             // addressof
#include "../type_traits/binds_temporary.hpp"  // binds_temporary
#include "../type_traits/type_traits.hpp"      // conjunction, is_...
#include "../utility/forward.hpp"              // forward
#include "../utility/move.hpp"                 // move
#include "./bad_optional_access.hpp"           // throw_bad_optional_access
#include "./in_place.hpp"                      // in_place_t
#include "./nullopt.hpp"                       // nullopt_t
#include "./optional.hpp"                      // the optional of a value


namespace re_std
{


//==============================================================================
// 1.  WHAT IT IS MADE OF
//==============================================================================

namespace internal
{

    // refers_to
    //   trait: whether an optional<Type&> can refer to what a Given is, and,
    // as IsLeft says, whether that would be left behind.
    template<typename Type,
             typename Given,
             bool     IsLeft = false>
    struct refers_to
        : conjunction<
              is_constructible<Type&, Given>,
              integral_constant<bool,
                                (binds_temporary<Type&, Given>::value ==
                                 IsLeft)> >
    {};

    // refers_to_value
    //   trait: the same for a Given that is no optional<Type&> and no
    // in_place_t.
    template<typename Type,
             typename Given,
             bool     IsLeft = false>
    struct refers_to_value
        : conjunction<
              negation<is_same<typename remove_cvref<Given>::type,
                               optional<Type&> > >,
              negation<is_same<typename remove_cvref<Given>::type,
                               in_place_t> >,
              refers_to<Type, Given, IsLeft> >
    {};

    // refers_into
    //   trait: the same for what an optional<Other> gives, a Given, where that
    // optional is not itself the object that is referred to.
    template<typename Type,
             typename Other,
             typename Given,
             bool     IsLeft = false>
    struct refers_into
        : conjunction<
              negation<is_same<typename remove_cv<Type>::type,
                               optional<Other> > >,
              negation<is_same<Type&, Other> >,
              refers_to<Type, Given, IsLeft> >
    {};

    // reference_iterators
    //   struct: the iterator of an optional<Type&>: none here, where Type is a
    // function or an array without a size.
    template<typename Type,
             bool     IsObject = ( (is_object<Type>::value) &&
                                   (!is_unbounded_array<Type>::value) )>
    struct reference_iterators
    {};

    // reference_iterators<Type, true>
    //   struct: the iterator over an object.
    template<typename Type>
    struct reference_iterators<Type, true>
    {
        // iterator
        //   type: an iterator over the one object, or none.
        typedef pointer_iterator<Type*, optional<Type&> > iterator;
    };

}  // internal


//==============================================================================
// 2.  OPTIONAL, OF A REFERENCE
//==============================================================================

// optional<Type&>
//   class: a reference to a Type, or none.
template<typename Type>
class optional<Type&>
    : public internal::reference_iterators<Type>  // iterator
{
    Type* m_at;

    template<typename Other>
    friend class optional;

    /**
     * @brief Refers to what a call gives.
     *
     * @param[in] _function  what is called.
     * @param[in] _value     what it is called with.
     */
    template<typename Function,
             typename Value>
    RE_STD_CONSTEXPR
    optional(
        internal::made_by_call,
        Function&& _function,
        Value&&    _value
    )
        : m_at(re_std::addressof(static_cast<Type&>(
              re_std::invoke(re_std::forward<Function>(_function),
                             re_std::forward<Value>(_value)))))
    {}

public:
    // value_type
    //   type: Type.
    typedef Type value_type;

    // ---- construction ------------------------------------------------

    /**
     * @brief Refers to nothing.
     */
    RE_STD_CONSTEXPR
    optional() noexcept
        : m_at(nullptr)
    {}

    /**
     * @brief Refers to nothing, made of nullopt.
     */
    RE_STD_CONSTEXPR
    optional(
        nullopt_t
    ) noexcept
        : m_at(nullptr)
    {}

    /**
     * @brief Refers to what _other refers to, or to nothing.
     */
    RE_STD_CONSTEXPR
    optional(
        const optional& _other
    ) noexcept = default;

    /**
     * @brief Refers to _object, asked by name.
     *
     * @param[in] _object  what it refers to, or what gives a reference to that.
     */
    template<typename Given,
             typename enable_if<internal::refers_to<Type, Given>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        in_place_t,
        Given&& _object
    ) noexcept(is_nothrow_constructible<Type&, Given>::value)
        : m_at(re_std::addressof(static_cast<Type&>(
              re_std::forward<Given>(_object))))
    {}

    /**
     * @brief Refers to _object.
     *
     * @param[in] _object  what it refers to, or what gives a reference to that.
     */
    template<typename Given,
             typename enable_if<
                 conjunction<
                     internal::refers_to_value<Type, Given>,
                     is_convertible<Given, Type&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        Given&& _object
    ) noexcept(is_nothrow_constructible<Type&, Given>::value)
        : m_at(re_std::addressof(static_cast<Type&>(
              re_std::forward<Given>(_object))))
    {}

    /**
     * @brief Refers to _object, which gives a reference by name alone.
     *
     * @param[in] _object  what it refers to, or what gives a reference to that.
     */
    template<typename Given,
             typename enable_if<
                 conjunction<
                     internal::refers_to_value<Type, Given>,
                     negation<is_convertible<Given, Type&> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        Given&& _object
    ) noexcept(is_nothrow_constructible<Type&, Given>::value)
        : m_at(re_std::addressof(static_cast<Type&>(
              re_std::forward<Given>(_object))))
    {}

    /**
     * @brief Deleted: a reference made of the argument would be left behind.
     */
    template<typename Given,
             typename enable_if<
                 internal::refers_to_value<Type, Given, true>::value,
                 int>::type = 0>
    optional(
        Given&&
    ) = delete;

    /**
     * @brief Refers to what _other holds or refers to, or to nothing.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, Other&>,
                     is_convertible<Other&, Type&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        optional<Other>& _other
    ) noexcept(is_nothrow_constructible<Type&, Other&>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*_other))
               : nullptr)
    {}

    /**
     * @brief Refers to what _other holds or refers to, or to nothing; asked by
     *        name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, Other&>,
                     negation<is_convertible<Other&, Type&> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        optional<Other>& _other
    ) noexcept(is_nothrow_constructible<Type&, Other&>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*_other))
               : nullptr)
    {}

    /**
     * @brief Deleted: a reference made of what the argument holds would be left
     *        behind.
     */
    template<typename Other,
             typename enable_if<
                 internal::refers_into<Type, Other, Other&, true>::value,
                 int>::type = 0>
    optional(
        optional<Other>&
    ) = delete;

    /**
     * @brief Refers to what _other, a const one, holds or refers to, or to
     *        nothing.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, const Other&>,
                     is_convertible<const Other&, Type&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        const optional<Other>& _other
    ) noexcept(is_nothrow_constructible<Type&, const Other&>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*_other))
               : nullptr)
    {}

    /**
     * @brief Refers to what _other, a const one, holds or refers to, or to
     *        nothing; asked by name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, const Other&>,
                     negation<is_convertible<const Other&, Type&> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        const optional<Other>& _other
    ) noexcept(is_nothrow_constructible<Type&, const Other&>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*_other))
               : nullptr)
    {}

    /**
     * @brief Deleted: a reference made of what the argument holds would be left
     *        behind.
     */
    template<typename Other,
             typename enable_if<
                 internal::refers_into<Type, Other, const Other&, true>::value,
                 int>::type = 0>
    optional(
        const optional<Other>&
    ) = delete;

    /**
     * @brief Refers to what _other, an rvalue, holds or refers to, or to
     *        nothing.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, Other>,
                     is_convertible<Other, Type&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        optional<Other>&& _other
    ) noexcept(is_nothrow_constructible<Type&, Other>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*re_std::move(_other)))
               : nullptr)
    {}

    /**
     * @brief Refers to what _other, an rvalue, holds or refers to, or to
     *        nothing; asked by name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, Other>,
                     negation<is_convertible<Other, Type&> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        optional<Other>&& _other
    ) noexcept(is_nothrow_constructible<Type&, Other>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*re_std::move(_other)))
               : nullptr)
    {}

    /**
     * @brief Deleted: a reference made of what the argument holds would be left
     *        behind.
     */
    template<typename Other,
             typename enable_if<
                 internal::refers_into<Type, Other, Other, true>::value,
                 int>::type = 0>
    optional(
        optional<Other>&&
    ) = delete;

    /**
     * @brief Refers to what _other, a const rvalue, holds or refers to, or to
     *        nothing.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, const Other>,
                     is_convertible<const Other, Type&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        const optional<Other>&& _other
    ) noexcept(is_nothrow_constructible<Type&, const Other>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*re_std::move(_other)))
               : nullptr)
    {}

    /**
     * @brief Refers to what _other, a const rvalue, holds or refers to, or to
     *        nothing; asked by name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::refers_into<Type, Other, const Other>,
                     negation<is_convertible<const Other, Type&> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        const optional<Other>&& _other
    ) noexcept(is_nothrow_constructible<Type&, const Other>::value)
        : m_at(_other.has_value()
               ? re_std::addressof(static_cast<Type&>(*re_std::move(_other)))
               : nullptr)
    {}

    /**
     * @brief Deleted: a reference made of what the argument holds would be left
     *        behind.
     */
    template<typename Other,
             typename enable_if<
                 internal::refers_into<Type, Other, const Other, true>::value,
                 int>::type = 0>
    optional(
        const optional<Other>&&
    ) = delete;

    // ---- assignment --------------------------------------------------

    /**
     * @brief Refers to what _other refers to, or to nothing.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    optional&
    operator=(
        const optional& _other
    ) noexcept = default;

    /**
     * @brief Refers to nothing.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    optional&
    operator=(
        nullopt_t
    ) noexcept
    {
        m_at = nullptr;

        return *this;
    }

    /**
     * @brief Refers to _object.
     *
     * @param[in] _object  what it refers to, or what gives a reference to that.
     * @return the object.
     */
    template<typename Given>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<internal::refers_to<Type, Given>::value, Type&>::type
    emplace(
        Given&& _object
    ) noexcept(is_nothrow_constructible<Type&, Given>::value)
    {
        m_at = re_std::addressof(static_cast<Type&>(
            re_std::forward<Given>(_object)));

        return *m_at;
    }

    /**
     * @brief Exchanges what the two refer to; the objects stay as they are.
     *
     * @param[in,out] _other  the other optional.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    swap(
        optional& _other
    ) noexcept
    {
        Type* at = m_at;

        m_at        = _other.m_at;
        _other.m_at = at;

        return;
    }

    /**
     * @brief Refers to nothing.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    reset() noexcept
    {
        m_at = nullptr;

        return;
    }

    // ---- as a range ---------------------------------------------------

    /**
     * @brief Gives an iterator to the object.
     *
     * @return the iterator; end() where there is none.
     */
    template<typename Object = Type>
    RE_STD_CONSTEXPR
    typename internal::reference_iterators<Object>::iterator
    begin() const noexcept
    {
        return typename internal::reference_iterators<Object>::iterator(m_at);
    }

    /**
     * @brief Gives the end of the range.
     *
     * @return begin(), past the object where there is one.
     */
    template<typename Object = Type>
    RE_STD_CONSTEXPR
    typename internal::reference_iterators<Object>::iterator
    end() const noexcept
    {
        return (begin() + (m_at ? 1 : 0));
    }

    // ---- observers ---------------------------------------------------

    /**
     * @brief Says whether it refers to an object.
     *
     * @return true if it does.
     */
    RE_STD_CONSTEXPR
    bool
    has_value() const noexcept
    {
        return (m_at != nullptr);
    }

    /**
     * @brief Says whether it refers to an object.
     *
     * @return true if it does.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const noexcept
    {
        return (m_at != nullptr);
    }

    /**
     * @brief Gives a pointer to the object.
     *
     * @pre   There is one; not checked.
     * @return the pointer.
     */
    RE_STD_CONSTEXPR
    Type*
    operator->() const noexcept
    {
        return m_at;
    }

    /**
     * @brief Gives the object.
     *
     * @pre   There is one; not checked.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    Type&
    operator*() const noexcept
    {
        return *m_at;
    }

    /**
     * @brief Gives the object; throws bad_optional_access where there is none.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    Type&
    value() const
    {
        return ( m_at
                 ? *m_at
                 : (internal::throw_bad_optional_access(), *m_at) );
    }

    /**
     * @brief Gives a copy of the object, or where there is none what _other
     *        becomes.
     *
     * @param[in] _other  what stands in for the object, forwarded.
     * @return a value of the one or the other.
     */
    template<typename Other  = typename remove_cv<Type>::type,
             typename Object = Type>
    RE_STD_CONSTEXPR
    typename enable_if<
        ( (is_object<Object>::value) &&
          (!is_array<Object>::value) ),
        typename remove_cv<Object>::type>::type
    value_or(
        Other&& _other
    ) const
    {
        static_assert(
            ( (is_constructible<typename remove_cv<Type>::type,
                                Type&>::value) &&
              (is_convertible<Other,
                              typename remove_cv<Type>::type>::value) ),
            "re_std::optional: value_or gives a value, made of either");

        return ( m_at
                 ? static_cast<typename remove_cv<Type>::type>(*m_at)
                 : static_cast<typename remove_cv<Type>::type>(
                       re_std::forward<Other>(_other)) );
    }

    // ---- what is done with the object --------------------------------

    /**
     * @brief Calls _function with the object.
     *
     * @param[in] _function  what gives an optional.
     * @return what it gives, or an empty optional of that type.
     */
    template<typename Function>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, Type&>::type>::type
#endif
    and_then(
        Function&& _function
    ) const
    {
        // result
        //   type: the optional that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Type&>::type>::type result;

        static_assert(internal::is_optional<result>::value,
            "re_std::optional: and_then's function must give an optional");

        return ( m_at
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       *m_at))
                 : result() );
    }

    /**
     * @brief Calls _function with the object.
     *
     * @param[in] _function  what gives a value, or a reference to one.
     * @return an optional of what it gives, or an empty one.
     */
    template<typename Function>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    optional<typename remove_cv<
        typename invoke_result<Function, Type&>::type>::type>
#endif
    transform(
        Function&& _function
    ) const
    {
        // result
        //   type: an optional of what the function gives.
        typedef optional<typename remove_cv<
            typename invoke_result<Function, Type&>::type>::type> result;

        return ( m_at
                 ? result(internal::made_by_call(),
                          re_std::forward<Function>(_function),
                          *m_at)
                 : result() );
    }

    /**
     * @brief Gives the optional, or where it refers to nothing what _function
     *        gives.
     *
     * @param[in] _function  what gives an optional of this type.
     * @return the one or the other.
     */
    template<typename Function,
             typename enable_if<is_invocable<Function>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    optional
    or_else(
        Function&& _function
    ) const
    {
        static_assert(is_same<typename remove_cvref<
                                  typename invoke_result<Function>::type>::type,
                              optional>::value,
            "re_std::optional: or_else's function must give the same optional");

        return ( m_at
                 ? *this
                 : optional(re_std::invoke(
                       re_std::forward<Function>(_function))) );
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_REFERENCE_HPP
