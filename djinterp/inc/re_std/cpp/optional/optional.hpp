/*******************************************************************************
* djinterp [re_std]                                                 optional.hpp
*
* optional<T>, a value that may be there or not:
*   In the optional itself, without an allocation and without a value of T's
* that would have to stand for none. optional<T&>, which refers to an object or
* to nothing, is in optional_reference.hpp, which this header brings.
*
*   std's IS C++17'S; THIS ONE IS THERE FROM C++11, with what later standards
* added: and_then, transform and or_else (C++23), begin and end, by which an
* optional is a range of one element or none, and optional<T&> (C++26).
*
*   AS std's IS MADE.
*     - Copying, moving, assigning and ending are trivial where they are so for
*       T, and are not there where T has none of them: optional_base.hpp.
*     - A constructor is explicit where T's own is.
*     - An optional of another type gives its value; but where T can be made of
*       that optional itself, it is a value like any other.
*     - `o = {}` empties it.
*
*   IN A CONSTANT EXPRESSION.
*     C++11  what makes one of nothing, of a value and in place; every look at
*            a const one; and copies where T's are trivial.
*     C++14  looks at one that is not const.
*     C++20  all of it: a value's life is begun by construct_at there.
*
*   value() ASKS AND * DOES NOT.
*   value() throws bad_optional_access where there is none; * and -> are not to
* be used then, and do not check, as std's do not.
*
* HOW TO USE
* ----------
*   Include this header for re_std::optional, part of re_std's <optional>; it
* needs C++11 or later:
*
*     re_std::optional<int> found = index_of(text, 'x');
*     if (found)
*     {
*         use(*found);
*     }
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
* path:      /inc/re_std/cpp/optional/optional.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IT IS MADE OF
    ------------------
2.  OPTIONAL
    --------
3.  DEDUCTION
    ---------
*/

#ifndef RE_STD_OPTIONAL_HPP
#define RE_STD_OPTIONAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../functional/invoke.hpp"              // invoke
#include "../iterator/pointer_iterator.hpp"      // pointer_iterator
#include "../memory/addressof.hpp"               // addressof
#include "../type_traits/converts_from_any.hpp"  // converts_from_any
#include "../type_traits/type_traits.hpp"        // conjunction, is_...
#include "../utility/declval.hpp"                // declval
#include "../utility/forward.hpp"                // forward
#include "../utility/move.hpp"                   // move
#include "../utility/swap.hpp"                   // internal::swap_at
#include "./bad_optional_access.hpp"             // throw_bad_optional_access
#include "./in_place.hpp"                        // in_place, in_place_t
#include "./nullopt.hpp"                         // nullopt_t
#include "./optional_base.hpp"                   // optional_base


namespace re_std
{

// forward declarations
template<typename Type>
class optional;  // 2 below


//==============================================================================
// 1.  WHAT IT IS MADE OF
//==============================================================================

namespace internal
{

    // is_optional
    //   trait: whether a type is an optional: not here.
    template<typename Type>
    struct is_optional
        : false_type
    {};

    // is_optional<optional<Type>>
    //   trait: true.
    template<typename Type>
    struct is_optional<optional<Type> >
        : true_type
    {};

    // converts_from_optional
    //   trait: whether a Type can be made of an optional<Other> itself, in
    // which case an optional<Type> takes it for a value and does not look
    // inside.
    template<typename Type,
             typename Other>
    struct converts_from_optional
        : converts_from_any<Type, optional<Other> >
    {};

    // assigns_from_optional
    //   trait: whether one can be assigned to a Type besides.
    template<typename Type,
             typename Other>
    struct assigns_from_optional
        : disjunction<
              converts_from_optional<Type, Other>,
              is_assignable<Type&, optional<Other>&>,
              is_assignable<Type&, const optional<Other>&>,
              is_assignable<Type&, optional<Other>&&>,
              is_assignable<Type&, const optional<Other>&&> >
    {};

    // optional_takes
    //   trait: whether an optional<Type> is made of an Other as a value of its
    // own. The questions are asked in turn, and no further than to the first
    // that says no: Type may be a type whose constructors ask about this
    // optional.
    template<typename Type,
             typename Other>
    struct optional_takes
        : conjunction<
              negation<is_same<typename remove_cvref<Other>::type,
                               optional<Type> > >,
              negation<is_same<typename remove_cvref<Other>::type,
                               in_place_t> >,
              negation<is_same<typename remove_cvref<Other>::type,
                               nullopt_t> >,
              disjunction<
                  negation<is_same<typename remove_cv<Type>::type, bool> >,
                  negation<is_optional<typename remove_cvref<Other>::type> > >,
              is_constructible<Type, Other> >
    {};

    // optional_is_assigned
    //   trait: whether an Other is assigned to an optional<Type> as a value of
    // its own. A scalar of Type itself is not, so that `o = {}` makes an empty
    // optional.
    template<typename Type,
             typename Other>
    struct optional_is_assigned
        : conjunction<
              negation<is_same<typename remove_cvref<Other>::type,
                               optional<Type> > >,
              negation<is_same<typename remove_cvref<Other>::type,
                               nullopt_t> >,
              negation<conjunction<is_scalar<Type>,
                                   is_same<Type,
                                           typename decay<Other>::type> > >,
              is_constructible<Type, Other>,
              is_assignable<Type&, Other> >
    {};

    // optional_looks_in
    //   trait: whether an optional<Type> is made of what an optional<Other>
    // holds, which comes as a Given.
    template<typename Type,
             typename Other,
             typename Given>
    struct optional_looks_in
        : conjunction<
              negation<is_same<Type, Other> >,
              is_constructible<Type, Given>,
              disjunction<
                  is_same<typename remove_cv<Type>::type, bool>,
                  negation<converts_from_optional<Type, Other> > > >
    {};

    // optional_is_assigned_from
    //   trait: whether it is assigned that.
    template<typename Type,
             typename Other,
             typename Given>
    struct optional_is_assigned_from
        : conjunction<
              negation<is_same<Type, Other> >,
              is_constructible<Type, Given>,
              is_assignable<Type&, Given>,
              negation<assigns_from_optional<Type, Other> > >
    {};

    // is_kept_in_optional
    //   trait: whether an optional may hold a Type.
    template<typename Type>
    struct is_kept_in_optional
        : integral_constant<bool,
              ( (is_object<Type>::value)      &&
                (!is_array<Type>::value)      &&
                (!is_same<typename remove_cv<Type>::type,
                          nullopt_t>::value)  &&
                (!is_same<typename remove_cv<Type>::type,
                          in_place_t>::value) )>
    {};

}  // internal


//==============================================================================
// 2.  OPTIONAL
//==============================================================================

// optional
//   class: a value of a Type, or none.
template<typename Type>
class optional
    : private internal::optional_base<Type>
{
    // base
    //   type: what holds the value, and copies and assigns it.
    typedef internal::optional_base<Type> base;

    // room
    //   type: the class of the base in which the value is.
    typedef internal::optional_storage<typename remove_cv<Type>::type> room;

    static_assert(internal::is_kept_in_optional<Type>::value,
        "re_std::optional holds an object, or refers to one: no array, no "
        "rvalue reference, neither nullopt_t nor in_place_t");

    static_assert(is_destructible<Type>::value,
        "re_std::optional: what it holds must have a destructor to call");

    template<typename Other>
    friend class optional;

    /**
     * @brief Makes a value of what a call gives, without moving it from C++17
     *        on.
     *
     * @param[in] _function  what is called.
     * @param[in] _value     what it is called with.
     */
    template<typename Function,
             typename Value>
    RE_STD_CONSTEXPR
    optional(
        internal::made_by_call _tag,
        Function&&             _function,
        Value&&                _value
    )
        : base(_tag,
               re_std::forward<Function>(_function),
               re_std::forward<Value>(_value))
    {}

public:
    // value_type
    //   type: Type.
    typedef Type value_type;

    // iterator
    //   type: an iterator over the one element, or none.
    typedef internal::pointer_iterator<Type*, optional> iterator;

    // const_iterator
    //   type: the same of a const optional.
    typedef internal::pointer_iterator<const Type*, optional> const_iterator;

    // ---- construction ------------------------------------------------

    /**
     * @brief Makes an empty optional.
     */
    RE_STD_CONSTEXPR
    optional() RE_STD_NOEXCEPT
        : base()
    {}

    /**
     * @brief Makes an empty optional, of nullopt.
     */
    RE_STD_CONSTEXPR
    optional(
        nullopt_t
    ) RE_STD_NOEXCEPT
        : base()
    {}

    // the constructors that copy and move, and the assignments, are the base's:
    // written here they would be trivial for no Type

    /**
     * @brief Makes a value of _args.
     *
     * @param[in] _args  what it is made of, forwarded.
     */
    template<typename... Args,
             typename enable_if<is_constructible<Type, Args...>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        in_place_t,
        Args&&... _args
    ) noexcept(is_nothrow_constructible<Type, Args...>::value)
        : base(in_place, re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes a value of a list and _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     */
    template<typename    Item,
             typename... Args,
             typename enable_if<
                 is_constructible<Type,
                                  std::initializer_list<Item>&,
                                  Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        in_place_t,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) noexcept(is_nothrow_constructible<Type,
                                        std::initializer_list<Item>&,
                                        Args...>::value)
        : base(in_place, _list, re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes a value of _value.
     *
     * @param[in] _value  what it is made of, forwarded.
     */
    template<typename Other = typename remove_cv<Type>::type,
             typename enable_if<
                 conjunction<
                     internal::optional_takes<Type, Other>,
                     is_convertible<Other, Type> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        Other&& _value
    ) noexcept(is_nothrow_constructible<Type, Other>::value)
        : base(in_place, re_std::forward<Other>(_value))
    {}

    /**
     * @brief Makes a value of _value, where asked by name alone, as Type is
     *        made of one.
     *
     * @param[in] _value  what it is made of, forwarded.
     */
    template<typename Other = typename remove_cv<Type>::type,
             typename enable_if<
                 conjunction<
                     internal::optional_takes<Type, Other>,
                     negation<is_convertible<Other, Type> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        Other&& _value
    ) noexcept(is_nothrow_constructible<Type, Other>::value)
        : base(in_place, re_std::forward<Other>(_value))
    {}

    /**
     * @brief Makes a value of what _other holds, or an empty optional
     *        where it is empty.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::optional_looks_in<Type, Other, const Other&>,
                     is_convertible<const Other&, Type> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    optional(
        const optional<Other>& _other
    ) noexcept(is_nothrow_constructible<Type, const Other&>::value)
        : base()
    {
        if (_other.has_value())
        {
            this->construct(*_other);
        }
    }

    /**
     * @brief Makes a value of what _other holds, or an empty optional
     *        where it is empty; asked by name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::optional_looks_in<Type, Other, const Other&>,
                     negation<is_convertible<const Other&, Type> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    optional(
        const optional<Other>& _other
    ) noexcept(is_nothrow_constructible<Type, const Other&>::value)
        : base()
    {
        if (_other.has_value())
        {
            this->construct(*_other);
        }
    }

    /**
     * @brief Makes a value of what _other holds, by moving it, or an empty
     *        optional where it is empty.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::optional_looks_in<Type, Other, Other>,
                     is_convertible<Other, Type> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    optional(
        optional<Other>&& _other
    ) noexcept(is_nothrow_constructible<Type, Other>::value)
        : base()
    {
        if (_other.has_value())
        {
            this->construct(*re_std::move(_other));
        }
    }

    /**
     * @brief Makes a value of what _other holds, by moving it, or an empty
     *        optional where it is empty; asked by name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     internal::optional_looks_in<Type, Other, Other>,
                     negation<is_convertible<Other, Type> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    optional(
        optional<Other>&& _other
    ) noexcept(is_nothrow_constructible<Type, Other>::value)
        : base()
    {
        if (_other.has_value())
        {
            this->construct(*re_std::move(_other));
        }
    }

    // ---- assignment --------------------------------------------------

    /**
     * @brief Empties the optional.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    optional&
    operator=(
        nullopt_t
    ) RE_STD_NOEXCEPT
    {
        this->destroy();

        return *this;
    }

    /**
     * @brief Assigns _value to the value, or makes one of it.
     *
     * @param[in] _value  the value, forwarded.
     * @return *this.
     */
    template<typename Other = typename remove_cv<Type>::type,
             typename enable_if<
                 internal::optional_is_assigned<Type, Other>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    optional&
    operator=(
        Other&& _value
    ) noexcept( (is_nothrow_constructible<Type, Other>::value) &&
                (is_nothrow_assignable<Type&, Other>::value) )
    {
        this->assign_value(re_std::forward<Other>(_value));

        return *this;
    }

    /**
     * @brief Assigns what _other holds, or empties the optional where it
     *        is empty.
     *
     * @param[in] _other  the other optional.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<
                 internal::optional_is_assigned_from<Type,
                                                     Other,
                                                     const Other&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    optional&
    operator=(
        const optional<Other>& _other
    ) noexcept( (is_nothrow_constructible<Type, const Other&>::value) &&
                (is_nothrow_assignable<Type&, const Other&>::value) )
    {
        if (_other.has_value())
        {
            this->assign_value(*_other);
        }
        else
        {
            this->destroy();
        }

        return *this;
    }

    /**
     * @brief Assigns what _other holds, by moving it, or empties the optional
     *        where it is empty.
     *
     * @param[in] _other  the other optional.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<
                 internal::optional_is_assigned_from<Type, Other, Other>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    optional&
    operator=(
        optional<Other>&& _other
    ) noexcept( (is_nothrow_constructible<Type, Other>::value) &&
                (is_nothrow_assignable<Type&, Other>::value) )
    {
        if (_other.has_value())
        {
            this->assign_value(*re_std::move(_other));
        }
        else
        {
            this->destroy();
        }

        return *this;
    }

    /**
     * @brief Ends the value, if there is one, and makes another of _args.
     *
     * @note    Where that throws the optional is empty.
     *
     * @param[in] _args  what it is made of, forwarded.
     * @return the value.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    Type&
    emplace(
        Args&&... _args
    )
    {
        this->destroy();
        this->construct(re_std::forward<Args>(_args)...);

        return this->m_value;
    }

    /**
     * @brief Ends the value, if there is one, and makes another of a list and
     *        _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     * @return the value.
     */
    template<typename    Item,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename enable_if<
        is_constructible<Type, std::initializer_list<Item>&, Args...>::value,
        Type&>::type
    emplace(
        std::initializer_list<Item> _list,
        Args&&...                   _args
    )
    {
        this->destroy();
        this->construct(_list,
                        re_std::forward<Args>(_args)...);

        return this->m_value;
    }

    /**
     * @brief Exchanges the two optionals: their values, or the one that there
     *        is and none.
     *
     * @param[in,out] _other  the other optional.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        optional& _other
    ) noexcept( (is_nothrow_move_constructible<Type>::value) &&
                (is_nothrow_swappable<Type>::value) )
    {
        static_assert(is_move_constructible<Type>::value,
            "re_std::optional: what is swapped must be movable");

        if ( (this->m_engaged) &&
             (_other.m_engaged) )
        {
            internal::swap_at(re_std::addressof(this->m_value),
                              re_std::addressof(_other.m_value));
        }
        else if (this->m_engaged)
        {
            _other.construct(re_std::move(this->m_value));
            this->destroy();
        }
        else if (_other.m_engaged)
        {
            this->construct(re_std::move(_other.m_value));
            _other.destroy();
        }

        return;
    }

    /**
     * @brief Empties the optional.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reset() RE_STD_NOEXCEPT
    {
        this->destroy();

        return;
    }

    // ---- as a range ---------------------------------------------------

    /**
     * @brief Gives an iterator to the value.
     *
     * @return the iterator; end() where there is none.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin() RE_STD_NOEXCEPT
    {
        return iterator(re_std::addressof(static_cast<Type&>(this->m_value)));
    }

    /**
     * @brief Gives an iterator to the value of a const optional.
     *
     * @return the iterator; end() where there is none.
     */
    RE_STD_CONSTEXPR
    const_iterator
    begin() const RE_STD_NOEXCEPT
    {
        return const_iterator(re_std::addressof(
            static_cast<const Type&>(this->m_value)));
    }

    /**
     * @brief Gives the end of the range.
     *
     * @return begin(), past the value where there is one.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    end() RE_STD_NOEXCEPT
    {
        return (begin() + (this->m_engaged ? 1 : 0));
    }

    /**
     * @brief Gives the end of the range of a const optional.
     *
     * @return begin(), past the value where there is one.
     */
    RE_STD_CONSTEXPR
    const_iterator
    end() const RE_STD_NOEXCEPT
    {
        return (begin() + (this->m_engaged ? 1 : 0));
    }

    // ---- observers ---------------------------------------------------

    /**
     * @brief Says whether there is a value.
     *
     * @return true if there is one.
     */
    RE_STD_CONSTEXPR
    bool
    has_value() const RE_STD_NOEXCEPT
    {
        return this->m_engaged;
    }

    /**
     * @brief Says whether there is a value.
     *
     * @return true if there is one.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return this->m_engaged;
    }

    /**
     * @brief Gives a pointer to the value of a const optional.
     *
     * @pre   There is one; not checked.
     * @return the pointer.
     */
    RE_STD_CONSTEXPR
    const Type*
    operator->() const RE_STD_NOEXCEPT
    {
        return re_std::addressof(this->m_value);
    }

    /**
     * @brief Gives a pointer to the value.
     *
     * @pre   There is one; not checked.
     * @return the pointer.
     */
    RE_STD_CONSTEXPR_CPP14
    Type*
    operator->() RE_STD_NOEXCEPT
    {
        return re_std::addressof(this->m_value);
    }

    /**
     * @brief Gives the value of a const optional.
     *
     * @pre   There is one; not checked.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&
    operator*() const& RE_STD_NOEXCEPT
    {
        return this->m_value;
    }

    /**
     * @brief Gives the value.
     *
     * @pre   There is one; not checked.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&
    operator*() & RE_STD_NOEXCEPT
    {
        return this->m_value;
    }

    /**
     * @brief Gives the value, to be moved from.
     *
     * @pre   There is one; not checked.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&&
    operator*() && RE_STD_NOEXCEPT
    {
        return static_cast<Type&&>(this->m_value);
    }

    /**
     * @brief Gives the value of a const optional, as an rvalue.
     *
     * @pre   There is one; not checked.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&&
    operator*() const&& RE_STD_NOEXCEPT
    {
        return static_cast<const Type&&>(this->m_value);
    }

    /**
     * @brief Gives the value of a const optional; throws bad_optional_access
     *        where there is none.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&
    value() const&
    {
        return ( this->m_engaged
                 ? this->m_value
                 : ( internal::throw_bad_optional_access(),
                     this->m_value ) );
    }

    /**
     * @brief Gives the value; throws bad_optional_access where there is
     *        none.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&
    value() &
    {
        if (!this->m_engaged)
        {
            internal::throw_bad_optional_access();
        }

        return this->m_value;
    }

    /**
     * @brief Gives the value, to be moved from; throws bad_optional_access
     *        where there is none.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&&
    value() &&
    {
        if (!this->m_engaged)
        {
            internal::throw_bad_optional_access();
        }

        return static_cast<Type&&>(this->m_value);
    }

    /**
     * @brief Gives the value of a const optional, as an rvalue; throws
     *        bad_optional_access where there is none.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&&
    value() const&&
    {
        return ( this->m_engaged
                 ? static_cast<const Type&&>(this->m_value)
                 : ( internal::throw_bad_optional_access(),
                     static_cast<const Type&&>(this->m_value) ) );
    }

    /**
     * @brief Gives the value, or where there is none what _other becomes.
     *
     * @param[in] _other  what stands in for the value, forwarded.
     * @return the value, or _other as one.
     */
    template<typename Other = typename remove_cv<Type>::type>
    RE_STD_CONSTEXPR
    typename remove_cv<Type>::type
    value_or(
        Other&& _other
    ) const&
    {
        static_assert( ( (is_copy_constructible<Type>::value) &&
                         (is_convertible<Other, Type>::value) ),
            "re_std::optional: value_or gives a value, made of either");

        return ( this->m_engaged
                 ? this->m_value
                 : static_cast<typename remove_cv<Type>::type>(
                       re_std::forward<Other>(_other)) );
    }

    /**
     * @brief Gives the value by moving it, or where there is none what _other
     *        becomes.
     *
     * @param[in] _other  what stands in for the value, forwarded.
     * @return the value, or _other as one.
     */
    template<typename Other = typename remove_cv<Type>::type>
    RE_STD_CONSTEXPR_CPP14
    typename remove_cv<Type>::type
    value_or(
        Other&& _other
    ) &&
    {
        static_assert( ( (is_move_constructible<Type>::value) &&
                         (is_convertible<Other, Type>::value) ),
            "re_std::optional: value_or gives a value, made of either");

        return ( this->m_engaged
                 ? re_std::move(this->m_value)
                 : static_cast<typename remove_cv<Type>::type>(
                       re_std::forward<Other>(_other)) );
    }

    // ---- what is done with the value ---------------------------------
    // the results are deduced from C++14 on, so that a function is not asked
    // about a value that it is not called with

    /**
     * @brief Calls _function with the value.
     *
     * @param[in] _function  what gives an optional.
     * @return what it gives, or an empty optional of that type.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, Type&>::type>::type
#endif
    and_then(
        Function&& _function
    ) &
    {
        // result
        //   type: the optional that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Type&>::type>::type result;

        static_assert(internal::is_optional<result>::value,
            "re_std::optional: and_then's function must give an optional");

        return ( this->m_engaged
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       static_cast<Type&>(this->m_value)))
                 : result() );
    }

    /**
     * @brief Calls _function with the value of a const optional.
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
        typename invoke_result<Function, const Type&>::type>::type
#endif
    and_then(
        Function&& _function
    ) const&
    {
        // result
        //   type: the optional that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, const Type&>::type>::type result;

        static_assert(internal::is_optional<result>::value,
            "re_std::optional: and_then's function must give an optional");

        return ( this->m_engaged
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       static_cast<const Type&>(this->m_value)))
                 : result() );
    }

    /**
     * @brief Calls _function with the value, to be moved from.
     *
     * @param[in] _function  what gives an optional.
     * @return what it gives, or an empty optional of that type.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, Type>::type>::type
#endif
    and_then(
        Function&& _function
    ) &&
    {
        // result
        //   type: the optional that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Type>::type>::type result;

        static_assert(internal::is_optional<result>::value,
            "re_std::optional: and_then's function must give an optional");

        return ( this->m_engaged
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       static_cast<Type&&>(this->m_value)))
                 : result() );
    }

    /**
     * @brief Calls _function with the value of a const optional, as an rvalue.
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
        typename invoke_result<Function, const Type>::type>::type
#endif
    and_then(
        Function&& _function
    ) const&&
    {
        // result
        //   type: the optional that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, const Type>::type>::type result;

        static_assert(internal::is_optional<result>::value,
            "re_std::optional: and_then's function must give an optional");

        return ( this->m_engaged
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       static_cast<const Type&&>(this->m_value)))
                 : result() );
    }

    /**
     * @brief Calls _function with the value.
     *
     * @param[in] _function  what gives a value, or a reference to one.
     * @return an optional of what it gives, or an empty one.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    optional<typename remove_cv<
        typename invoke_result<Function, Type&>::type>::type>
#endif
    transform(
        Function&& _function
    ) &
    {
        // result
        //   type: an optional of what the function gives.
        typedef optional<typename remove_cv<
            typename invoke_result<Function, Type&>::type>::type> result;

        return ( this->m_engaged
                 ? result(internal::made_by_call(),
                          re_std::forward<Function>(_function),
                          static_cast<Type&>(this->m_value))
                 : result() );
    }

    /**
     * @brief Calls _function with the value of a const optional.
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
        typename invoke_result<Function, const Type&>::type>::type>
#endif
    transform(
        Function&& _function
    ) const&
    {
        // result
        //   type: an optional of what the function gives.
        typedef optional<typename remove_cv<
            typename invoke_result<Function, const Type&>::type>::type> result;

        return ( this->m_engaged
                 ? result(internal::made_by_call(),
                          re_std::forward<Function>(_function),
                          static_cast<const Type&>(this->m_value))
                 : result() );
    }

    /**
     * @brief Calls _function with the value, to be moved from.
     *
     * @param[in] _function  what gives a value, or a reference to one.
     * @return an optional of what it gives, or an empty one.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    optional<typename remove_cv<
        typename invoke_result<Function, Type>::type>::type>
#endif
    transform(
        Function&& _function
    ) &&
    {
        // result
        //   type: an optional of what the function gives.
        typedef optional<typename remove_cv<
            typename invoke_result<Function, Type>::type>::type> result;

        return ( this->m_engaged
                 ? result(internal::made_by_call(),
                          re_std::forward<Function>(_function),
                          static_cast<Type&&>(this->m_value))
                 : result() );
    }

    /**
     * @brief Calls _function with the value of a const optional, as an rvalue.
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
        typename invoke_result<Function, const Type>::type>::type>
#endif
    transform(
        Function&& _function
    ) const&&
    {
        // result
        //   type: an optional of what the function gives.
        typedef optional<typename remove_cv<
            typename invoke_result<Function, const Type>::type>::type> result;

        return ( this->m_engaged
                 ? result(internal::made_by_call(),
                          re_std::forward<Function>(_function),
                          static_cast<const Type&&>(this->m_value))
                 : result() );
    }

    /**
     * @brief Gives the optional, or where it is empty what _function gives.
     *
     * @param[in] _function  what gives an optional of this type.
     * @return the one or the other.
     */
    template<typename Function,
             typename enable_if<
                 conjunction<is_copy_constructible<Type>,
                             is_invocable<Function> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional
    or_else(
        Function&& _function
    ) const&
    {
        static_assert(is_same<typename remove_cvref<
                                  typename invoke_result<Function>::type>::type,
                              optional>::value,
            "re_std::optional: or_else's function must give the same optional");

        return ( this->m_engaged
                 ? optional(*this)
                 : optional(re_std::invoke(
                       re_std::forward<Function>(_function))) );
    }

    /**
     * @brief Gives the optional by moving it, or where it is empty what
     *        _function gives.
     *
     * @param[in] _function  what gives an optional of this type.
     * @return the one or the other.
     */
    template<typename Function,
             typename enable_if<
                 conjunction<is_move_constructible<Type>,
                             is_invocable<Function> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    optional
    or_else(
        Function&& _function
    ) &&
    {
        static_assert(is_same<typename remove_cvref<
                                  typename invoke_result<Function>::type>::type,
                              optional>::value,
            "re_std::optional: or_else's function must give the same optional");

        return ( this->m_engaged
                 ? optional(re_std::move(*this))
                 : optional(re_std::invoke(
                       re_std::forward<Function>(_function))) );
    }
};


//==============================================================================
// 3.  DEDUCTION
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // optional(Type)
    //   guide: an optional of the value that is given.
    template<typename Type>
    optional(Type) -> optional<Type>;
#endif

}  // re_std

// re_std
#include "./optional_reference.hpp"  // optional<T&>

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_HPP
