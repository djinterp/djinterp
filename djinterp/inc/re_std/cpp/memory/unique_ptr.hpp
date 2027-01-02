/*******************************************************************************
* djinterp [re_std]                                               unique_ptr.hpp
*
* unique_ptr:
*   unique_ptr<T> owns an object and unique_ptr<T[]> an array: it deletes what
* it points at when it ends, when it is told to point elsewhere, and at no
* other time; and it is moved and not copied, so that one owns it at a time.
*
*   THE DELETER is default_delete, or a function object, a pointer to a function
* or a reference to either. It says which type of pointer is owned: its member
* type pointer, where it has one. One that has nothing in it takes no room
* (owned_pointer.hpp).
*
*   WHAT IT IS MADE OF is asked first, so that is_constructible and its kin tell
* the truth: one whose deleter is a pointer to a function cannot be made without
* one, a reference to a deleter takes no temporary, and one to an array takes no
* pointer to a derived class.
*
*   PORTABILITY:
*   From C++11 on. The null ones are made in constant expressions there, all
* else from C++20 on, as new and delete are; std has that from C++23. Two
* pointers are ordered by less of the type that they have in common, which
* orders all of them, and from C++20 on by <=>, too. A deleter whose pointer's *
* gives a value that a reference would be made of is refused where the compiler
* can tell (LWG 4148); and * of a unique_ptr<void> is no expression (LWG 4324).
*
* HOW TO USE
* ----------
*   unique_ptr<int> p(new int(5)); or make_unique<int>(5); *p is 5; move(p)
* gives it to another.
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
* path:      /inc/re_std/cpp/memory/unique_ptr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNIQUE_PTR_HPP
#define RE_STD_MEMORY_UNIQUE_PTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // nullptr_t, size_t
// re_std
#include "../compare/compare"              // three_way_comparable_with
#include "../functional/less.hpp"          // less
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/declval.hpp"          // declval
#include "../utility/forward.hpp"          // forward
#include "./default_delete.hpp"            // default_delete
#include "./owned_pointer.hpp"             // owned_pointer


namespace re_std
{

// unique_ptr
//   class: declared here, for its default.
template<typename Type,
         typename Deleter = default_delete<Type> >
class unique_ptr;

namespace internal
{

    // points_at_array_of
    //   trait: whether a unique_ptr to an array takes a pointer of a type: its
    // own type of pointer, or a pointer to elements that differ in const alone.
    template<typename Given,
             typename Pointer,
             typename Element,
             typename = void>
    struct points_at_array_of
        : is_same<Given, Pointer>
    {};

    // points_at_array_of<Given*, Element*, Element, void_t<...>>
    //   trait: where both are pointers of the language, and there are arrays of
    // what the one points at.
    template<typename Given,
             typename Element>
    struct points_at_array_of<Given*, Element*, Element, void_t<Given (*)[]> >
        : is_convertible<Given (*)[], Element (*)[]>
    {};

    // deleter_comes_from
    //   trait: whether a deleter is made of that of another unique_ptr: a
    // reference of the same type alone.
    template<typename Deleter,
             typename Other>
    struct deleter_comes_from
        : conditional<is_reference<Deleter>::value,
                      is_same<Other, Deleter>,
                      is_convertible<Other, Deleter> >::type
    {};

    // is_array_given_by
    //   trait: whether a unique_ptr to an array takes what another has: both
    // with pointers of the language, to elements that differ in const alone.
    template<typename Other,
             typename Pointer,
             typename Element,
             bool     IsArray = is_array<typename Other::owned_type>::value>
    struct is_array_given_by
        : false_type
    {};

    // is_array_given_by<Other, Element*, Element, true>
    //   trait: where the other is one to an array, too.
    template<typename Other,
             typename Element>
    struct is_array_given_by<Other, Element*, Element, true>
        : conjunction<is_same<typename Other::pointer,
                              typename Other::element_type*>,
                      is_convertible<typename Other::element_type (*)[],
                                     Element (*)[]> >
    {};

}  // internal

// unique_ptr
//   class: a pointer to what it owns alone, and deletes in the end.
template<typename Type,
         typename Deleter>
class unique_ptr
{
public:
    // pointer
    //   type: the pointer: the deleter's own type, where it has one.
    typedef typename re_std::internal::deleter_pointer<Type, Deleter>::type
        pointer;

    // element_type
    //   type: what it points at.
    typedef Type element_type;

    // deleter_type
    //   type: what deletes it.
    typedef Deleter deleter_type;

    // owned_type
    //   type: what the unique_ptr says it points at. re_std's own.
    typedef Type owned_type;

    /**
     * @brief Points nowhere.
     */
    template<typename Held = Deleter,
             typename enable_if<
                 re_std::internal::is_made_by_itself<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    unique_ptr() RE_STD_NOEXCEPT
        : m_owned()
    {}

    /**
     * @brief Points nowhere.
     */
    template<typename Held = Deleter,
             typename enable_if<
                 re_std::internal::is_made_by_itself<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    unique_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_owned()
    {}

    /**
     * @brief Owns what a pointer points at.
     *
     * @param[in] _pointer  the pointer.
     */
    template<typename Held = Deleter,
             typename enable_if<
                 re_std::internal::is_made_by_itself<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    unique_ptr(
        pointer _pointer
    ) RE_STD_NOEXCEPT
        : m_owned(_pointer)
    {}

    /**
     * @brief Owns it, with a copy of a deleter, or with a reference to one.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Held = Deleter,
             typename enable_if<is_copy_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr(
        pointer             _pointer,
        const deleter_type& _deleter
    ) RE_STD_NOEXCEPT
        : m_owned(_pointer, _deleter)
    {}

    /**
     * @brief Owns it, with a deleter that is moved from.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Held = Deleter,
             typename enable_if<is_move_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr(
        pointer                          _pointer,
        typename enable_if<!is_lvalue_reference<Held>::value,
                       Held&&>::type _deleter
    ) RE_STD_NOEXCEPT
        : m_owned(_pointer, re_std::forward<Held>(_deleter))
    {}

    // a reference to a deleter that is gone at the end of the line
    template<typename Held = Deleter,
             typename Bare = typename remove_reference<Held>::type>
    unique_ptr(
        pointer,
        typename enable_if<is_lvalue_reference<Held>::value, Bare&&>::type
    ) = delete;

    unique_ptr(
        unique_ptr&&
    ) = default;

    /**
     * @brief Takes what one of another type has, whose pointer is one of this
     *        type too.
     *
     * @param[in,out] _other  the other one, which has none after that.
     */
    template<typename Other,
             typename OtherDeleter,
             typename enable_if<
                 ( (!is_array<Other>::value)  &&
                   (is_convertible<
                       typename unique_ptr<Other, OtherDeleter>::pointer,
                       pointer>::value)       &&
                   (re_std::internal::deleter_comes_from<
                       Deleter,
                       OtherDeleter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr(
        unique_ptr<Other, OtherDeleter>&& _other
    ) RE_STD_NOEXCEPT
        : m_owned(_other.release(),
                  re_std::forward<OtherDeleter>(_other.get_deleter()))
    {}

    unique_ptr(
        const unique_ptr&
    ) = delete;

    /**
     * @brief Deletes what it owns.
     */
    RE_STD_CONSTEXPR_CPP20
    ~unique_ptr()
    {
        m_owned.reset(pointer());
    }

    unique_ptr&
    operator=(
        const unique_ptr&
    ) = delete;

    unique_ptr&
    operator=(
        unique_ptr&&
    ) = default;

    /**
     * @brief Deletes what it owns, and takes what one of another type has.
     *
     * @param[in,out] _other  the other one, which has none after that.
     * @return this one.
     */
    template<typename Other,
             typename OtherDeleter,
             typename enable_if<
                 ( (!is_array<Other>::value)  &&
                   (is_convertible<
                       typename unique_ptr<Other, OtherDeleter>::pointer,
                       pointer>::value)       &&
                   (is_assignable<Deleter&, OtherDeleter&&>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr&
    operator=(
        unique_ptr<Other, OtherDeleter>&& _other
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(_other.release());
        m_owned.deleter() = re_std::forward<OtherDeleter>(_other.get_deleter());

        return *this;
    }

    /**
     * @brief Deletes what it owns.
     *
     * @return this one.
     */
    RE_STD_CONSTEXPR_CPP20
    unique_ptr&
    operator=(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(pointer());

        return *this;
    }

    /**
     * @brief Gives what it points at.
     *
     * @pre   It points at something.
     * @return a reference to it.
     */
    template<typename Held = pointer,
             typename      = decltype(*re_std::declval<Held>())>
    RE_STD_CONSTEXPR_CPP20
    typename add_lvalue_reference<Type>::type
    operator*() const noexcept(noexcept(*re_std::declval<Held>()))
    {
#if RE_STD_HAS_REFERENCE_CONVERTS_FROM_TEMPORARY
        static_assert(!reference_converts_from_temporary<
                          typename add_lvalue_reference<Type>::type,
                          decltype(*re_std::declval<Held>())>::value,
                      "a unique_ptr's * must not refer to a temporary");
#endif
        return *this->get();
    }

    /**
     * @brief Gives the pointer, for a member of what it points at.
     *
     * @return the pointer.
     */
    RE_STD_CONSTEXPR_CPP20
    pointer
    operator->() const RE_STD_NOEXCEPT
    {
        return m_owned.pointer();
    }

    /**
     * @brief Gives the pointer.
     *
     * @return the pointer.
     */
    RE_STD_CONSTEXPR_CPP20
    pointer
    get() const RE_STD_NOEXCEPT
    {
        return m_owned.pointer();
    }

    /**
     * @brief Gives the deleter.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    deleter_type&
    get_deleter() RE_STD_NOEXCEPT
    {
        return m_owned.deleter();
    }

    /**
     * @brief Gives the deleter.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    const deleter_type&
    get_deleter() const RE_STD_NOEXCEPT
    {
        return m_owned.deleter();
    }

    /**
     * @brief Says whether it owns something.
     *
     * @return false where it points nowhere.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_owned.pointer() != pointer();
    }

    /**
     * @brief Lets go of what it owns, without deleting it.
     *
     * @return the pointer, which is the caller's to delete.
     */
    RE_STD_CONSTEXPR_CPP20
    pointer
    release() RE_STD_NOEXCEPT
    {
        return m_owned.release();
    }

    /**
     * @brief Owns something else, and deletes what was there.
     *
     * @param[in] _pointer  the pointer.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reset(
        pointer _pointer = pointer()
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(_pointer);

        return;
    }

    /**
     * @brief Exchanges what two own.
     *
     * @param[in,out] _other  the other one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        unique_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        m_owned.swap(_other.m_owned);

        return;
    }

private:
    // m_owned
    //   member: the pointer and its deleter.
    re_std::internal::owned_pointer<pointer, Deleter> m_owned;
};

// unique_ptr<Type[], Deleter>
//   class: a pointer to the first element of an array that it owns.
template<typename Type,
         typename Deleter>
class unique_ptr<Type[], Deleter>
{
public:
    // pointer
    //   type: the pointer: the deleter's own type, where it has one.
    typedef typename re_std::internal::deleter_pointer<Type, Deleter>::type
        pointer;

    // element_type
    //   type: an element.
    typedef Type element_type;

    // deleter_type
    //   type: what deletes it.
    typedef Deleter deleter_type;

    // owned_type
    //   type: what the unique_ptr says it points at. re_std's own.
    typedef Type owned_type[];

    /**
     * @brief Points nowhere.
     */
    template<typename Held = Deleter,
             typename enable_if<
                 re_std::internal::is_made_by_itself<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    unique_ptr() RE_STD_NOEXCEPT
        : m_owned()
    {}

    /**
     * @brief Points nowhere.
     */
    template<typename Held = Deleter,
             typename enable_if<
                 re_std::internal::is_made_by_itself<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    unique_ptr(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
        : m_owned()
    {}

    /**
     * @brief Owns the array that a pointer points at.
     *
     * @param[in] _pointer  the pointer.
     */
    template<typename Given,
             typename Held = Deleter,
             typename enable_if<
                 ( (re_std::internal::is_made_by_itself<Held>::value) &&
                   (re_std::internal::points_at_array_of<Given, pointer, Type>
                        ::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    unique_ptr(
        Given _pointer
    ) RE_STD_NOEXCEPT
        : m_owned(_pointer)
    {}

    /**
     * @brief Owns it, with a copy of a deleter, or with a reference to one.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Given,
             typename Held = Deleter,
             typename enable_if<
                 ( (is_copy_constructible<Held>::value) &&
                   (( (re_std::internal::points_at_array_of<
                       Given,
                       pointer,
                       Type>
                           ::value) ||
                      (is_same<Given, std::nullptr_t>::value) )) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr(
        Given               _pointer,
        const deleter_type& _deleter
    ) RE_STD_NOEXCEPT
        : m_owned(_pointer, _deleter)
    {}

    /**
     * @brief Owns it, with a deleter that is moved from.
     *
     * @param[in] _pointer  the pointer.
     * @param[in] _deleter  what deletes it.
     */
    template<typename Given,
             typename Held = Deleter,
             typename enable_if<
                 ( (is_move_constructible<Held>::value) &&
                   (( (re_std::internal::points_at_array_of<
                       Given,
                       pointer,
                       Type>
                           ::value) ||
                      (is_same<Given, std::nullptr_t>::value) )) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr(
        Given                            _pointer,
        typename enable_if<!is_lvalue_reference<Held>::value,
                       Held&&>::type _deleter
    ) RE_STD_NOEXCEPT
        : m_owned(_pointer, re_std::forward<Held>(_deleter))
    {}

    // a reference to a deleter that is gone at the end of the line
    template<typename Given,
             typename Held = Deleter,
             typename Bare = typename remove_reference<Held>::type>
    unique_ptr(
        Given,
        typename enable_if<is_lvalue_reference<Held>::value, Bare&&>::type
    ) = delete;

    unique_ptr(
        unique_ptr&&
    ) = default;

    /**
     * @brief Takes what one of another type has, whose pointer is one of this
     *        type too.
     *
     * @param[in,out] _other  the other one, which has none after that.
     */
    template<typename Other,
             typename OtherDeleter,
             typename enable_if<
                 ( (re_std::internal::is_array_given_by<
                        unique_ptr<Other, OtherDeleter>,
                        pointer,
                        Type>::value) &&
                   (re_std::internal::deleter_comes_from<
                       Deleter,
                       OtherDeleter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr(
        unique_ptr<Other, OtherDeleter>&& _other
    ) RE_STD_NOEXCEPT
        : m_owned(_other.release(),
                  re_std::forward<OtherDeleter>(_other.get_deleter()))
    {}

    unique_ptr(
        const unique_ptr&
    ) = delete;

    /**
     * @brief Deletes what it owns.
     */
    RE_STD_CONSTEXPR_CPP20
    ~unique_ptr()
    {
        m_owned.reset(pointer());
    }

    unique_ptr&
    operator=(
        const unique_ptr&
    ) = delete;

    unique_ptr&
    operator=(
        unique_ptr&&
    ) = default;

    /**
     * @brief Deletes what it owns, and takes what one of another type has.
     *
     * @param[in,out] _other  the other one, which has none after that.
     * @return this one.
     */
    template<typename Other,
             typename OtherDeleter,
             typename enable_if<
                 ( (re_std::internal::is_array_given_by<
                        unique_ptr<Other, OtherDeleter>,
                        pointer,
                        Type>::value) &&
                   (is_assignable<Deleter&, OtherDeleter&&>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    unique_ptr&
    operator=(
        unique_ptr<Other, OtherDeleter>&& _other
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(_other.release());
        m_owned.deleter() = re_std::forward<OtherDeleter>(_other.get_deleter());

        return *this;
    }

    /**
     * @brief Deletes what it owns.
     *
     * @return this one.
     */
    RE_STD_CONSTEXPR_CPP20
    unique_ptr&
    operator=(
        std::nullptr_t
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(pointer());

        return *this;
    }

    /**
     * @brief Gives an element.
     *
     * @param[in] _index  its number.
     * @pre   There is one of that number.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    element_type&
    operator[](
        std::size_t _index
    ) const
    {
        return m_owned.pointer()[_index];
    }

    /**
     * @brief Gives the pointer.
     *
     * @return the pointer.
     */
    RE_STD_CONSTEXPR_CPP20
    pointer
    get() const RE_STD_NOEXCEPT
    {
        return m_owned.pointer();
    }

    /**
     * @brief Gives the deleter.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    deleter_type&
    get_deleter() RE_STD_NOEXCEPT
    {
        return m_owned.deleter();
    }

    /**
     * @brief Gives the deleter.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    const deleter_type&
    get_deleter() const RE_STD_NOEXCEPT
    {
        return m_owned.deleter();
    }

    /**
     * @brief Says whether it owns something.
     *
     * @return false where it points nowhere.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_owned.pointer() != pointer();
    }

    /**
     * @brief Lets go of what it owns, without deleting it.
     *
     * @return the pointer, which is the caller's to delete.
     */
    RE_STD_CONSTEXPR_CPP20
    pointer
    release() RE_STD_NOEXCEPT
    {
        return m_owned.release();
    }

    /**
     * @brief Owns another array, and deletes the one that was there.
     *
     * @param[in] _pointer  the pointer.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::points_at_array_of<Given, pointer, Type>
                     ::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    reset(
        Given _pointer
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(_pointer);

        return;
    }

    /**
     * @brief Deletes what it owns.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reset(
        std::nullptr_t = nullptr
    ) RE_STD_NOEXCEPT
    {
        m_owned.reset(pointer());

        return;
    }

    /**
     * @brief Exchanges what two own.
     *
     * @param[in,out] _other  the other one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        unique_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        m_owned.swap(_other.m_owned);

        return;
    }

private:
    // m_owned
    //   member: the pointer and its deleter.
    re_std::internal::owned_pointer<pointer, Deleter> m_owned;
};


//==============================================================================
// 3.  COMPARISONS
//==============================================================================

/**
 * @brief Says whether two point at the same.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    return _a.get() == _b.get();
}

#if (!RE_STD_LANG_IS_CPP20_OR_HIGHER)
/**
 * @brief Says whether two point at something else.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    return !(_a == _b);
}
#endif

/**
 * @brief Says whether one comes before another, by an order of all pointers.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
RE_STD_CONSTEXPR_CPP20
bool
operator<(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    typedef typename common_type<
        typename unique_ptr<TypeA, DeleterA>::pointer,
        typename unique_ptr<TypeB, DeleterB>::pointer>::type common_pointer;

    return less<common_pointer>()(_a.get(), _b.get());
}

/**
 * @brief Says whether one comes after another.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
RE_STD_CONSTEXPR_CPP20
bool
operator>(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    return _b < _a;
}

/**
 * @brief Says whether one does not come after another.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
RE_STD_CONSTEXPR_CPP20
bool
operator<=(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    return !(_b < _a);
}

/**
 * @brief Says whether one does not come before another.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
RE_STD_CONSTEXPR_CPP20
bool
operator>=(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    return !(_a < _b);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
/**
 * @brief Orders two.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return their order.
 */
template<typename TypeA,
         typename DeleterA,
         typename TypeB,
         typename DeleterB>
requires three_way_comparable_with<
             typename unique_ptr<TypeA, DeleterA>::pointer,
             typename unique_ptr<TypeB, DeleterB>::pointer>
RE_STD_CONSTEXPR_CPP20
compare_three_way_result_t<
    typename unique_ptr<TypeA, DeleterA>::pointer,
    typename unique_ptr<TypeB, DeleterB>::pointer>
operator<=>(
    const unique_ptr<TypeA, DeleterA>& _a,
    const unique_ptr<TypeB, DeleterB>& _b
)
{
    return compare_three_way()(_a.get(), _b.get());
}
#endif

/**
 * @brief Says whether one points nowhere.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return !_pointer;
}

#if (!RE_STD_LANG_IS_CPP20_OR_HIGHER)
/**
 * @brief Says whether one points nowhere.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    std::nullptr_t,
    const unique_ptr<Type, Deleter>& _pointer
) RE_STD_NOEXCEPT
{
    return !_pointer;
}

/**
 * @brief Says whether one points at something.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_pointer);
}

/**
 * @brief Says whether one points at something.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    std::nullptr_t,
    const unique_ptr<Type, Deleter>& _pointer
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(_pointer);
}
#endif

/**
 * @brief Says whether a pointer comes before the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator<(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
)
{
    typedef typename unique_ptr<Type, Deleter>::pointer pointer;

    return less<pointer>()(_pointer.get(), nullptr);
}

/**
 * @brief Says whether the null pointer comes before a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator<(
    std::nullptr_t,
    const unique_ptr<Type, Deleter>& _pointer
)
{
    typedef typename unique_ptr<Type, Deleter>::pointer pointer;

    return less<pointer>()(nullptr, _pointer.get());
}

/**
 * @brief Says whether a pointer comes after the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator>(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
)
{
    return nullptr < _pointer;
}

/**
 * @brief Says whether the null pointer comes after a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator>(
    std::nullptr_t,
    const unique_ptr<Type, Deleter>& _pointer
)
{
    return _pointer < nullptr;
}

/**
 * @brief Says whether a pointer does not come after the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator<=(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
)
{
    return !(nullptr < _pointer);
}

/**
 * @brief Says whether the null pointer does not come after a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator<=(
    std::nullptr_t,
    const unique_ptr<Type, Deleter>& _pointer
)
{
    return !(_pointer < nullptr);
}

/**
 * @brief Says whether a pointer does not come before the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator>=(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
)
{
    return !(_pointer < nullptr);
}

/**
 * @brief Says whether the null pointer does not come before a pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return true if so.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
bool
operator>=(
    std::nullptr_t,
    const unique_ptr<Type, Deleter>& _pointer
)
{
    return !(nullptr < _pointer);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
/**
 * @brief Orders a pointer and the null pointer.
 *
 * @param[in] _pointer  the pointer.
 * @return their order.
 */
template<typename Type,
         typename Deleter>
requires three_way_comparable<typename unique_ptr<Type, Deleter>::pointer>
RE_STD_CONSTEXPR_CPP20
compare_three_way_result_t<typename unique_ptr<Type, Deleter>::pointer>
operator<=>(
    const unique_ptr<Type, Deleter>& _pointer,
    std::nullptr_t
)
{
    typedef typename unique_ptr<Type, Deleter>::pointer pointer;

    return compare_three_way()(_pointer.get(), static_cast<pointer>(nullptr));
}
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNIQUE_PTR_HPP
