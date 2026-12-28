/*******************************************************************************
* djinterp [re_std]                                                 weak_ptr.hpp
*
* weak_ptr:
*   Looks at an object that shared_ptrs own, without owning it: what they
* delete it does not keep. lock gives a shared_ptr, or an empty one where the
* object is gone; expired says which. Two objects that point at one another
* end if one of them does so by a weak_ptr.
*
* HOW TO USE
* ----------
*   weak_ptr<int> w = p; if (shared_ptr<int> q = w.lock()) *q is there.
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
* path:      /inc/re_std/cpp/memory/weak_ptr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_WEAK_PTR_HPP
#define RE_STD_MEMORY_WEAK_PTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/hash.hpp"          // hash
#include "../functional/less.hpp"          // less
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/move.hpp"             // move
#include "./shared_ptr.hpp"                // shared_ptr
#include "./sp_control_block.hpp"          // the blocks that count


namespace re_std
{

// weak_ptr
//   class: a pointer to what shared_ptrs own, which does not keep it: it says
// whether it is there still, and gives a shared_ptr where it is.
template<typename Type>
class weak_ptr
{
public:
    // element_type
    //   type: what it points at; of an array, an element.
    typedef typename remove_extent<Type>::type element_type;

    /**
     * @brief Looks at nothing.
     */
    RE_STD_CONSTEXPR
    weak_ptr() RE_STD_NOEXCEPT
        : m_pointer(nullptr),
          m_control(nullptr)
    {}

    /**
     * @brief Looks at what another does.
     *
     * @param[in] _other  the other one.
     */
    weak_ptr(
        const weak_ptr& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        this->count();
    }

    /**
     * @brief Looks at what one of another type does.
     *
     * @param[in] _other  the other one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    weak_ptr(
        const weak_ptr<Given>& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.pointer_for(this)),
          m_control(_other.m_control)
    {
        this->count();
    }

    /**
     * @brief Looks at what a shared_ptr owns.
     *
     * @param[in] _other  the other one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    weak_ptr(
        const shared_ptr<Given>& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        this->count();
    }

    /**
     * @brief Takes the place of another.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     */
    weak_ptr(
        weak_ptr&& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.m_pointer),
          m_control(_other.m_control)
    {
        _other.m_pointer = nullptr;
        _other.m_control = nullptr;
    }

    /**
     * @brief Takes the place of one of another type.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    weak_ptr(
        weak_ptr<Given>&& _other
    ) RE_STD_NOEXCEPT
        : m_pointer(_other.pointer_for(this)),
          m_control(_other.m_control)
    {
        _other.m_pointer = nullptr;
        _other.m_control = nullptr;
    }

    /**
     * @brief Looks at it no more.
     */
    ~weak_ptr()
    {
        if (m_control != nullptr)
        {
            m_control->weak_release();
        }
    }

    /**
     * @brief Looks at what another does.
     *
     * @param[in] _other  the other one.
     * @return this one.
     */
    weak_ptr&
    operator=(
        const weak_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Looks at what one of another type does.
     *
     * @param[in] _other  the other one.
     * @return this one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    weak_ptr&
    operator=(
        const weak_ptr<Given>& _other
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Looks at what a shared_ptr owns.
     *
     * @param[in] _other  the other one.
     * @return this one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    weak_ptr&
    operator=(
        const shared_ptr<Given>& _other
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Takes the place of another.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     * @return this one.
     */
    weak_ptr&
    operator=(
        weak_ptr&& _other
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(re_std::move(_other)).swap(*this);

        return *this;
    }

    /**
     * @brief Takes the place of one of another type.
     *
     * @param[in,out] _other  the other one, which has nothing after that.
     * @return this one.
     */
    template<typename Given,
             typename enable_if<
                 re_std::internal::sp_is_compatible<Given, Type>::value,
                 int>::type = 0>
    weak_ptr&
    operator=(
        weak_ptr<Given>&& _other
    ) RE_STD_NOEXCEPT
    {
        weak_ptr(re_std::move(_other)).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges what two look at.
     *
     * @param[in,out] _other  the other one.
     */
    void
    swap(
        weak_ptr& _other
    ) RE_STD_NOEXCEPT
    {
        element_type* const pointer = m_pointer;
        re_std::internal::sp_control_block_base* const control = m_control;

        m_pointer        = _other.m_pointer;
        m_control        = _other.m_control;
        _other.m_pointer = pointer;
        _other.m_control = control;

        return;
    }

    /**
     * @brief Looks at nothing any more.
     */
    void
    reset() RE_STD_NOEXCEPT
    {
        weak_ptr().swap(*this);

        return;
    }

    /**
     * @brief Says how many own it.
     *
     * @return the count.
     */
    long
    use_count() const RE_STD_NOEXCEPT
    {
        return (m_control != nullptr) ? m_control->use_count() : 0L;
    }

    /**
     * @brief Says whether what it looked at is gone.
     *
     * @return true if so.
     */
    bool
    expired() const RE_STD_NOEXCEPT
    {
        return this->use_count() == 0L;
    }

    /**
     * @brief Owns what it looks at.
     *
     * @return one that owns it, or nothing where it is gone.
     */
    shared_ptr<Type>
    lock() const RE_STD_NOEXCEPT
    {
        shared_ptr<Type> out;

        if ( (m_control != nullptr) &&
             (m_control->add_ref_if_nonzero()) )
        {
            out.m_pointer = m_pointer;
            out.m_control = m_control;
        }

        return out;
    }

    /**
     * @brief Says whether what it looks at comes before what a shared_ptr has
     *        to do with, by the block that counts.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_before(
        const shared_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        typedef re_std::internal::sp_control_block_base* control;

        return less<control>()(m_control,
                               re_std::internal::sp_access::control(_other));
    }

    /**
     * @brief Says whether what it looks at comes before what a weak_ptr has to
     *        do with, by the block that counts.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_before(
        const weak_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        typedef re_std::internal::sp_control_block_base* control;

        return less<control>()(m_control,
                               re_std::internal::sp_access::control(_other));
    }

    /**
     * @brief Says whether a shared_ptr has to do with the same.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_equal(
        const shared_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        return m_control == re_std::internal::sp_access::control(_other);
    }

    /**
     * @brief Says whether a weak_ptr has to do with the same.
     *
     * @param[in] _other  the other one.
     * @return true if so.
     */
    template<typename Other>
    bool
    owner_equal(
        const weak_ptr<Other>& _other
    ) const RE_STD_NOEXCEPT
    {
        return m_control == re_std::internal::sp_access::control(_other);
    }

    /**
     * @brief Gives a number for what counts, the same for all that have to do
     *        with it.
     *
     * @return the hash.
     */
    std::size_t
    owner_hash() const RE_STD_NOEXCEPT
    {
        return hash<re_std::internal::sp_control_block_base*>()(m_control);
    }

private:
    // those that look at the same, and those that own it
    template<typename Other>
    friend class weak_ptr;

    template<typename Other>
    friend class shared_ptr;

    friend struct re_std::internal::sp_access;

    /**
     * @brief Counts one more, where something is looked at.
     */
    void
    count() RE_STD_NOEXCEPT
    {
        if (m_control != nullptr)
        {
            m_control->weak_add_ref();
        }

        return;
    }

    /**
     * @brief Gives the pointer to a weak_ptr of the same type.
     *
     * @return the pointer.
     */
    element_type*
    pointer_for(
        const weak_ptr*
    ) const RE_STD_NOEXCEPT
    {
        return m_pointer;
    }

    /**
     * @brief Gives the pointer to one of another type. What it points at has to
     *        be there for that: a pointer to a virtual base is read from the
     *        object.
     *
     * @return the pointer, or null where that is gone.
     */
    template<typename Other>
    typename weak_ptr<Other>::element_type*
    pointer_for(
        const weak_ptr<Other>*
    ) const RE_STD_NOEXCEPT
    {
        return this->lock().get();
    }

    // m_pointer, m_control
    //   members: where it points, and the block that counts its owners.
    element_type*                            m_pointer;
    re_std::internal::sp_control_block_base* m_control;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // weak_ptr(shared_ptr)
    //   deduction guide: one of the same type.
    template<typename Type>
    weak_ptr(shared_ptr<Type>) -> weak_ptr<Type>;
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_WEAK_PTR_HPP
