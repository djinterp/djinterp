/*******************************************************************************
* djinterp [re_std]                                          common_iterator.hpp
*
* common_iterator class header:
*   common_iterator - erases an iterator/sentinel pair into a single type.
*
*   WHY IT IS NEEDED.
*   A C++20 range may end at a SENTINEL whose type differs from its iterator's.
* That is efficient - the sentinel can be an empty type testing a null
* terminator - but it is incompatible with every pre-C++20 algorithm, all of
* which take two iterators of the SAME type. common_iterator holds either an
* iterator or a sentinel in one type, so `common_iterator<I,S>(first)` and
* `common_iterator<I,S>(last)` form a pair the old algorithms accept.
*
*   THE STORAGE IS A TAGGED UNION, and it has to be: I and S are unrelated
* types, only one is ever live, and a struct holding both would pay for both on
* every copy. The union means the object is exactly as big as the larger
* alternative and a flag. Where the two are trivially copied, so is this.
*
*   THE COMPARISON RULES ARE THE SUBTLE PART.
*     iterator vs iterator  -> compare the iterators
*     iterator vs sentinel  -> compare iterator against sentinel (the real test)
*     sentinel vs sentinel  -> TRUE, unconditionally
*
*   That last one is easy to get wrong by trying to compare the sentinels
*   themselves. Two common_iterators both holding a sentinel both denote the
*   end of the range, so they are equal whatever the sentinels contain - and S
*   is not required to be equality-comparable with itself at all, so comparing
*   them may not even compile. Two iterators of different types that cannot be
*   compared are held for equal as well, as std has it.
*
*   IT IS A FORWARD ITERATOR AT MOST, as there is no way back from a sentinel.
*
*   PRECONDITION: dereferencing or incrementing while holding the SENTINEL is
* undefined. It is the end; there is nothing there. std says the same.
*
*   STD IS C++20; re_std IS C++11 - a nine-year back-port. It is constexpr from
* C++20, and below it where its two types are trivially copied.
*
* HOW TO USE
* ----------
*   Include this header for re_std::common_iterator, part of re_std's
* <iterator>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/common_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_COMMON_ITERATOR_HPP
#define RE_STD_ITERATOR_COMMON_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/ranges_comparisons.hpp"  // is_ranges_equal
#include "../memory/addressof.hpp"               // addressof
#include "../memory/construct_at.hpp"            // construct_at
#include "../type_traits/type_traits.hpp"        // conditional, is_...
#include "../utility/declval.hpp"                // declval
#include "../utility/move.hpp"                   // move
#include "./adaptor_members.hpp"                 // has_arrow, std's tags
#include "./algorithm_requirements.hpp"          // is_indirectly_swappable
#include "./iter_difference_t.hpp"               // iter_difference_t
#include "./iter_move.hpp"                       // ranges::iter_move
#include "./iter_reference_t.hpp"                // iter_reference_t
#include "./iter_swap.hpp"                       // ranges::iter_swap
#include "./iter_value_t.hpp"                    // iter_value_t
#include "./iterator_checks.hpp"                 // is_sentinel_for, ...
#include "./iterator_traits.hpp"                 // iterator_traits

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../concepts/default_initializable.hpp"  // the concept
#endif


namespace re_std
{

namespace internal
{

    // common_storage
    //   struct: holds an iterator or a sentinel, and which. Here for two types
    // that are trivially copied: the union is copied by its bytes.
    template<typename Iter,
             typename Sent,
             bool     IsTrivial = ( (is_trivially_copyable<Iter>::value) &&
                                    (is_trivially_copyable<Sent>::value) )>
    struct common_storage
    {
        // anonymous union
        //   union: the iterator or the sentinel, as m_is_iter says.
        union
        {
            Iter m_iter;
            Sent m_sent;
        };
        bool m_is_iter;

        /**
         * @brief Holds a value-initialized iterator.
         */
        RE_STD_CONSTEXPR
        common_storage()
            : m_iter(),
              m_is_iter(true)
        {}

        /**
         * @brief Holds an iterator.
         *
         * @param[in] _it  what the iterator is made of, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        common_storage(
            true_type,
            Other&& _it
        )
            : m_iter(static_cast<Other&&>(_it)),
              m_is_iter(true)
        {}

        /**
         * @brief Holds a sentinel.
         *
         * @param[in] _sent  what the sentinel is made of, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        common_storage(
            false_type,
            Other&& _sent
        )
            : m_sent(static_cast<Other&&>(_sent)),
              m_is_iter(false)
        {}

        /**
         * @brief Takes another iterator.
         *
         * @param[in] _it  what it takes its value from.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP14
        void take_iter(
            const Other& _it
        )
        {
            *this = common_storage(true_type(), _it);

            return;
        }

        /**
         * @brief Takes another sentinel.
         *
         * @param[in] _sent  what it takes its value from.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP14
        void take_sent(
            const Other& _sent
        )
        {
            *this = common_storage(false_type(), _sent);

            return;
        }
    };

    // common_storage<Iter, Sent, false>
    //   struct: the same for any other two.
    template<typename Iter,
             typename Sent>
    struct common_storage<Iter, Sent, false>
    {
        // anonymous union
        //   union: the iterator or the sentinel, as m_is_iter says.
        union
        {
            Iter m_iter;
            Sent m_sent;
        };
        bool m_is_iter;

        /**
         * @brief Holds a value-initialized iterator.
         */
        RE_STD_CONSTEXPR_CPP20
        common_storage()
            : m_iter(),
              m_is_iter(true)
        {}

        /**
         * @brief Holds an iterator.
         *
         * @param[in] _it  what the iterator is made of, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        common_storage(
            true_type,
            Other&& _it
        )
            : m_iter(static_cast<Other&&>(_it)),
              m_is_iter(true)
        {}

        /**
         * @brief Holds a sentinel.
         *
         * @param[in] _sent  what the sentinel is made of, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        common_storage(
            false_type,
            Other&& _sent
        )
            : m_sent(static_cast<Other&&>(_sent)),
              m_is_iter(false)
        {}

        /**
         * @brief Copies what _other holds.
         *
         * @param[in] _other  the storage to copy.
         */
        RE_STD_CONSTEXPR_CPP20
        common_storage(
            const common_storage& _other
        )
            : m_is_iter(_other.m_is_iter)
        {
            if (m_is_iter)
            {
                re_std::construct_at(re_std::addressof(m_iter),
                                     _other.m_iter);
            }
            else
            {
                re_std::construct_at(re_std::addressof(m_sent),
                                     _other.m_sent);
            }
        }

        /**
         * @brief Takes the value of what _other holds.
         *
         * @param[in] _other  the storage to copy.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        common_storage& operator=(
            const common_storage& _other
        )
        {
            if (this != re_std::addressof(_other))
            {
                if (_other.m_is_iter)
                {
                    take_iter(_other.m_iter);
                }
                else
                {
                    take_sent(_other.m_sent);
                }
            }

            return *this;
        }

        /**
         * @brief Destroys what is held.
         */
        RE_STD_CONSTEXPR_CPP20
        ~common_storage()
        {
            destroy();
        }

        /**
         * @brief Destroys what is held, and leaves nothing.
         */
        RE_STD_CONSTEXPR_CPP20
        void destroy()
        {
            if (m_is_iter)
            {
                m_iter.~Iter();
            }
            else
            {
                m_sent.~Sent();
            }

            return;
        }

        /**
         * @brief Takes another iterator: by assignment, where one is held.
         *
         * @param[in] _it  what it takes its value from.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        void take_iter(
            const Other& _it
        )
        {
            if (m_is_iter)
            {
                m_iter = _it;

                return;
            }

            // made first, so that nothing is lost if that throws
            Iter made(_it);
            destroy();
            re_std::construct_at(re_std::addressof(m_iter), re_std::move(made));
            m_is_iter = true;

            return;
        }

        /**
         * @brief Takes another sentinel: by assignment, where one is held.
         *
         * @param[in] _sent  what it takes its value from.
         */
        template<typename Other>
        RE_STD_CONSTEXPR_CPP20
        void take_sent(
            const Other& _sent
        )
        {
            if (!m_is_iter)
            {
                m_sent = _sent;

                return;
            }

            // made first, so that nothing is lost if that throws
            Sent made(_sent);
            destroy();
            re_std::construct_at(re_std::addressof(m_sent), re_std::move(made));
            m_is_iter = false;

            return;
        }
    };

    // common_arrow_proxy
    //   class: what -> gives of an iterator whose * gives a value: a copy of
    // it, to point to.
    template<typename Iter>
    class common_arrow_proxy
    {
        iter_value_t<Iter> m_kept;

    public:
        /**
         * @brief Keeps a value.
         *
         * @param[in] _value  what * gave.
         */
        RE_STD_CONSTEXPR explicit
        common_arrow_proxy(
            iter_reference_t<Iter>&& _value
        )
            : m_kept(re_std::move(_value))
        {}

        /**
         * @brief Returns a pointer to the value kept.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP14
        const iter_value_t<Iter>* operator->() const noexcept
        {
            return re_std::addressof(m_kept);
        }
    };

    // common_step_proxy
    //   class: what it++ gives of an iterator that cannot go the same way
    // again, and whose own it++ gives nothing: the value it was at.
    template<typename Iter>
    class common_step_proxy
    {
        iter_value_t<Iter> m_kept;

    public:
        /**
         * @brief Keeps a value.
         *
         * @param[in] _value  what * gave.
         */
        RE_STD_CONSTEXPR explicit
        common_step_proxy(
            iter_reference_t<Iter>&& _value
        )
            : m_kept(static_cast<iter_reference_t<Iter>&&>(_value))
        {}

        /**
         * @brief Returns the value kept.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR_CPP14
        const iter_value_t<Iter>& operator*() const noexcept
        {
            return m_kept;
        }
    };

    // common_arrow
    //   trait: the way of -> for an iterator: 1 its own, 2 the address of what
    // * refers to, 3 a copy to point to, 0 none.
    template<typename Iter,
             bool     IsRead = is_indirectly_readable<Iter>::value>
    struct common_arrow
        : integral_constant<int, 0>
    {};

    // common_arrow<Iter, true>
    //   trait: that of one that is read through.
    template<typename Iter>
    struct common_arrow<Iter, true>
        : integral_constant<
              int,
              has_arrow<Iter>::value                          ? 1 :
              is_reference<iter_reference_t<Iter> >::value    ? 2 :
              is_constructible<iter_value_t<Iter>,
                               iter_reference_t<Iter> >::value ? 3 : 0>
    {};

    // common_pointer
    //   trait: what -> gives of a common_iterator: void where there is none.
    template<typename Iter,
             int      Way = common_arrow<Iter>::value>
    struct common_pointer
    {
        // type
        //   type: void.
        typedef void type;
    };

    // common_pointer<Iter, 1>
    //   trait: the iterator itself, whose own -> is then called.
    template<typename Iter>
    struct common_pointer<Iter, 1>
    {
        // type
        //   type: Iter.
        typedef Iter type;
    };

    // common_pointer<Iter, 2>
    //   trait: a pointer to what * refers to.
    template<typename Iter>
    struct common_pointer<Iter, 2>
        : add_pointer<iter_reference_t<Iter> >
    {};

    // common_pointer<Iter, 3>
    //   trait: a copy, to point to.
    template<typename Iter>
    struct common_pointer<Iter, 3>
    {
        // type
        //   type: common_arrow_proxy<Iter>.
        typedef common_arrow_proxy<Iter> type;
    };

    // step_gives_something
    //   trait: whether *it++ has a meaning for an iterator: not here.
    template<typename Iter,
             typename = void>
    struct step_gives_something
        : false_type
    {};

    // step_gives_something<Iter, enable_if<...>>
    //   trait: true.
    template<typename Iter>
    struct step_gives_something<
        Iter,
        typename enable_if<
            !is_void<decltype(*re_std::declval<Iter&>()++)>::value>::type>
        : true_type
    {};

    // keeps_what_it_leaves
    //   trait: whether it++ has to keep the value it leaves, as the iterator's
    // own gives nothing: false, of one that is not read through.
    template<typename Iter,
             bool     IsRead = is_indirectly_readable<Iter>::value>
    struct keeps_what_it_leaves
        : false_type
    {};

    // keeps_what_it_leaves<Iter, true>
    //   trait: that.
    template<typename Iter>
    struct keeps_what_it_leaves<Iter, true>
        : conjunction<negation<step_gives_something<Iter> >,
                      is_constructible<iter_value_t<Iter>,
                                       iter_reference_t<Iter> >,
                      is_move_constructible<iter_value_t<Iter> > >
    {};

    // common_category
    //   struct: a common_iterator's iterator_category: none here, where its
    // difference type is wider than any integer, as the older algorithms could
    // not count with it.
    template<typename Iter,
             bool     IsCounted =
                 is_integral<iter_difference_t<Iter> >::value>
    struct common_category
    {};

    // old_category_of
    //   trait: an iterator's category: input, where it names none.
    template<typename Iter,
             typename = void>
    struct old_category_of
    {
        // type
        //   type: input_iterator_tag.
        typedef input_iterator_tag type;
    };

    // old_category_of<Iter, void_t<...>>
    //   trait: that.
    template<typename Iter>
    struct old_category_of<
        Iter,
        void_t<typename iterator_traits<Iter>::iterator_category> >
    {
        // type
        //   type: iterator_traits<Iter>::iterator_category.
        typedef typename iterator_traits<Iter>::iterator_category type;
    };

    // common_category<Iter, true>
    //   struct: forward, if Iter is one by the older rules, or else input.
    template<typename Iter>
    struct common_category<Iter, true>
    {
        // iterator_category
        //   type: std's tag for that.
        typedef typename conditional<
            is_base_of<forward_iterator_tag,
                       typename old_category_of<Iter>::type>::value,
            std_forward_tag,
            std_input_tag>::type iterator_category;
    };

    // common_members
    //   struct: a common_iterator's member types: of an iterator that is not
    // read through, the difference type alone.
    template<typename Iter,
             bool     IsInput = is_input_iterator<Iter>::value>
    struct common_members
    {
        // difference_type
        //   type: iter_difference_t<Iter>.
        typedef iter_difference_t<Iter> difference_type;
    };

    // common_members<Iter, true>
    //   struct: those of one that is.
    template<typename Iter>
    struct common_members<Iter, true>
        : common_category<Iter>
    {
        // iterator_concept
        //   type: std's forward_iterator_tag, if Iter may go the same way
        // again, or else its input_iterator_tag.
        typedef typename conditional<is_forward_iterator<Iter>::value,
                                     std_forward_tag,
                                     std_input_tag>::type iterator_concept;

        // value_type
        //   type: iter_value_t<Iter>.
        typedef iter_value_t<Iter> value_type;

        // difference_type
        //   type: iter_difference_t<Iter>.
        typedef iter_difference_t<Iter> difference_type;

        // pointer
        //   type: what -> gives, or void.
        typedef typename common_pointer<Iter>::type pointer;

        // reference
        //   type: iter_reference_t<Iter>.
        typedef iter_reference_t<Iter> reference;
    };

    // are_common_ends
    //   trait: whether two common_iterators can be compared: each one's
    // sentinel ends the other's iterator.
    template<typename IterA,
             typename SentA,
             typename IterB,
             typename SentB>
    struct are_common_ends
        : conjunction<is_sentinel_for<SentB, IterA>,
                      is_sentinel_for<SentA, IterB> >
    {};

    // are_sized_ends
    //   trait: whether they can be subtracted.
    template<typename IterA,
             typename SentA,
             typename IterB,
             typename SentB>
    struct are_sized_ends
        : conjunction<is_sized_sentinel_for<IterB, IterA>,
                      is_sized_sentinel_for<SentB, IterA>,
                      is_sized_sentinel_for<SentA, IterB> >
    {};

    /**
     * @brief Compares two iterators that can be compared.
     *
     * @param[in] _a  the left iterator.
     * @param[in] _b  the right iterator.
     * @return _a == _b.
     */
    template<typename IterA,
             typename IterB>
    RE_STD_CONSTEXPR
    bool
    common_equal(
        const IterA& _a,
        const IterB& _b,
        true_type
    )
    {
        return bool(_a == _b);
    }

    /**
     * @brief Compares two that cannot.
     *
     * @return true.
     */
    template<typename IterA,
             typename IterB>
    RE_STD_CONSTEXPR
    bool
    common_equal(
        const IterA&,
        const IterB&,
        false_type
    )
    {
        return true;
    }

}  // internal

// common_iterator
//   class: holds either an Iter or a Sent, presenting one iterator type.
template<typename Iter,
         typename Sent>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires (    input_or_output_iterator<Iter>
               && sentinel_for<Sent, Iter>
               && (!same_as<Iter, Sent>)
               && copyable<Iter> )
#endif
class common_iterator
    : public internal::common_members<Iter>
{
    // storage_type
    //   type: what holds the one or the other.
    typedef internal::common_storage<Iter, Sent> storage_type;

    storage_type m_held;

public:
    /**
     * @brief Makes a common_iterator holding a value-initialized iterator.
     */
    RE_STD_CONSTEXPR
    common_iterator()
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires default_initializable<Iter>
#endif
        : m_held()
    {}

    /**
     * @brief Makes a common_iterator holding the iterator _it.
     *
     * @param[in] _it  the iterator.
     */
    RE_STD_CONSTEXPR
    common_iterator(
        Iter _it
    )
        : m_held(true_type(), re_std::move(_it))
    {}

    /**
     * @brief Makes a common_iterator holding the sentinel _se.
     *
     * @param[in] _se  the sentinel.
     */
    RE_STD_CONSTEXPR
    common_iterator(
        Sent _se
    )
        : m_held(false_type(), re_std::move(_se))
    {}

    /**
     * @brief Converts a common_iterator of two convertible types.
     *
     * @param[in] _other  the common_iterator to copy.
     */
    template<typename IterB,
             typename SentB,
             typename = typename enable_if<
                 ( (!is_same<common_iterator<IterB, SentB>,
                             common_iterator>::value)           &&
                   (is_convertible<const IterB&, Iter>::value)  &&
                   (is_convertible<const SentB&, Sent>::value) )>::type>
    RE_STD_CONSTEXPR
    common_iterator(
        const common_iterator<IterB, SentB>& _other
    )
        : m_held(_other.holds_iterator()
                     ? storage_type(true_type(), _other.iter())
                     : storage_type(false_type(), _other.sent()))
    {}

    /**
     * @brief Assigns from a common_iterator of two types that can be assigned.
     *
     * @param[in] _other  the common_iterator to copy.
     * @return *this.
     */
    template<typename IterB,
             typename SentB,
             typename = typename enable_if<
                 ( (!is_same<common_iterator<IterB, SentB>,
                             common_iterator>::value)           &&
                   (is_convertible<const IterB&, Iter>::value)  &&
                   (is_convertible<const SentB&, Sent>::value)  &&
                   (is_assignable<Iter&, const IterB&>::value)  &&
                   (is_assignable<Sent&, const SentB&>::value) )>::type>
    RE_STD_CONSTEXPR_CPP14
    common_iterator& operator=(
        const common_iterator<IterB, SentB>& _other
    )
    {
        if (_other.holds_iterator())
        {
            m_held.take_iter(_other.iter());
        }
        else
        {
            m_held.take_sent(_other.sent());
        }

        return *this;
    }

    /**
     * @brief Dereferences the iterator held.
     *
     * @note    Undefined while it holds the sentinel; the header says why it is
     *          not checked.
     *
     * @pre It holds the iterator.
     * @return *iter().
     */
    template<typename It = Iter>
    RE_STD_CONSTEXPR_CPP14
    auto operator*()
        -> decltype(*re_std::declval<It&>())
    {
        return *m_held.m_iter;
    }

    /**
     * @brief Dereferences the iterator held, through a const common_iterator.
     *
     * @pre It holds the iterator.
     * @return *iter().
     */
    template<typename It = Iter>
    RE_STD_CONSTEXPR
    auto operator*() const
        -> decltype(*re_std::declval<const It&>())
    {
        return *m_held.m_iter;
    }

    /**
     * @brief Returns the iterator held, for its own ->.
     *
     * @pre It holds the iterator.
     * @return the iterator.
     */
    template<typename It = Iter,
             typename enable_if<internal::common_arrow<It>::value == 1,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    It operator->() const
    {
        return m_held.m_iter;
    }

    /**
     * @brief Returns the address of what the iterator held refers to, where it
     *        has no -> of its own.
     *
     * @pre It holds the iterator.
     * @return the address.
     */
    template<typename It = Iter,
             typename enable_if<internal::common_arrow<It>::value == 2,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename add_pointer<iter_reference_t<It> >::type
    operator->() const
    {
        auto&& at = *m_held.m_iter;

        return re_std::addressof(at);
    }

    /**
     * @brief Returns a copy of what the iterator held gives, to point to, where
     *        that is a value.
     *
     * @pre It holds the iterator.
     * @return the copy, with a -> of its own.
     */
    template<typename It = Iter,
             typename enable_if<internal::common_arrow<It>::value == 3,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    internal::common_arrow_proxy<It>
    operator->() const
    {
        return internal::common_arrow_proxy<It>(*m_held.m_iter);
    }

    /**
     * @brief Steps the iterator held.
     *
     * @pre It holds the iterator.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    common_iterator& operator++()
    {
        ++m_held.m_iter;

        return *this;
    }

    /**
     * @brief Steps the iterator held (postfix), one that may go the same way
     *        again.
     *
     * @pre It holds the iterator.
     * @return the common_iterator before.
     */
    template<typename It = Iter,
             typename enable_if<internal::is_forward_iterator<It>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    common_iterator operator++(
        int
    )
    {
        common_iterator tmp = *this;
        ++*this;

        return tmp;
    }

    /**
     * @brief Steps the iterator held (postfix), one that may not, and whose own
     *        step gives something, or nothing that could be kept.
     *
     * @pre It holds the iterator.
     * @return what iter()++ gives.
     */
    template<typename It = Iter,
             typename enable_if<
                 ( (!internal::is_forward_iterator<It>::value) &&
                   (!internal::keeps_what_it_leaves<It>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    auto operator++(
        int
    ) -> decltype(re_std::declval<It&>()++)
    {
        return m_held.m_iter++;
    }

    /**
     * @brief Steps the iterator held (postfix), one that may not, and whose own
     *        step gives nothing.
     *
     * @pre It holds the iterator.
     * @return the value it was at, for *it++.
     */
    template<typename It = Iter,
             typename enable_if<
                 ( (!internal::is_forward_iterator<It>::value) &&
                   (internal::keeps_what_it_leaves<It>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    internal::common_step_proxy<It> operator++(
        int
    )
    {
        internal::common_step_proxy<It> kept(**this);
        ++*this;

        return kept;
    }

    /**
     * @brief Tests whether it holds the iterator, not the sentinel.
     *
     * @return true when it does.
     */
    RE_STD_CONSTEXPR
    bool holds_iterator() const noexcept
    {
        return m_held.m_is_iter;
    }

    /**
     * @brief Returns the iterator held.
     *
     * @pre It holds the iterator.
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    const Iter& iter() const noexcept
    {
        return m_held.m_iter;
    }

    /**
     * @brief Returns the sentinel held.
     *
     * @pre It holds the sentinel.
     * @return the sentinel.
     */
    RE_STD_CONSTEXPR
    const Sent& sent() const noexcept
    {
        return m_held.m_sent;
    }

    // ---- comparisons ----

    /**
     * @brief Compares two common_iterators: two iterators by ==, an iterator
     *        and a sentinel by ==, and two sentinels as equal.
     *
     * @note    Two sentinels are equal unconditionally: both mean the end, and
     *          the header says why comparing them would be wrong.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return true when they denote the same position.
     */
    template<typename IterB,
             typename SentB,
             typename = typename enable_if<
                 internal::are_common_ends<Iter, Sent, IterB,
                                           SentB>::value>::type>
    friend RE_STD_CONSTEXPR
    bool operator==(
        const common_iterator&               _a,
        const common_iterator<IterB, SentB>& _b
    )
    {
        return _a.holds_iterator()
            ? ( _b.holds_iterator()
                    ? internal::common_equal(
                          _a.iter(),
                          _b.iter(),
                          integral_constant<
                              bool,
                              internal::is_ranges_equal<Iter,
                                                        IterB>::value>())
                    : bool(_a.iter() == _b.sent()) )
            : ( !_b.holds_iterator() || bool(_a.sent() == _b.iter()) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Compares two common_iterators for inequality.
     *
     * @param[in] _a  the left one.
     * @param[in] _b  the right one.
     * @return !(_a == _b).
     */
    template<typename IterB,
             typename SentB,
             typename = typename enable_if<
                 internal::are_common_ends<Iter, Sent, IterB,
                                           SentB>::value>::type>
    friend RE_STD_CONSTEXPR
    bool operator!=(
        const common_iterator&               _a,
        const common_iterator<IterB, SentB>& _b
    )
    {
        return !(_a == _b);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    // ---- for the algorithms of ranges ----

    /**
     * @brief Moves from the element that a common_iterator refers to, as its
     *        own iterator does.
     *
     * @param[in] _it  the common_iterator.
     * @pre    It holds the iterator.
     * @return what ranges::iter_move gives for _it.iter().
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_input_iterator<It>::value>::type>
    friend RE_STD_CONSTEXPR
    iter_rvalue_reference_t<It>
    iter_move(
        const common_iterator& _it
    ) noexcept(noexcept(ranges::iter_move(re_std::declval<const It&>())))
    {
        return ranges::iter_move(_it.iter());
    }

    /**
     * @brief Exchanges the elements that two common_iterators refer to, as
     *        their own iterators do.
     *
     * @param[in] _x  the first.
     * @param[in] _y  the second.
     * @pre    Both hold their iterators.
     */
    template<typename IterB,
             typename SentB,
             typename = typename enable_if<
                 internal::is_indirectly_swappable<IterB,
                                                   Iter>::value>::type>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const common_iterator&               _x,
        const common_iterator<IterB, SentB>& _y
    ) noexcept(noexcept(ranges::iter_swap(re_std::declval<const Iter&>(),
                                          re_std::declval<const IterB&>())))
    {
        ranges::iter_swap(_x.iter(), _y.iter());

        return;
    }
};

/**
 * @brief Measures the distance between two common_iterators, two sentinels
 *        being in one place.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return how many steps it is from _b to _a.
 */
template<typename IterA,
         typename SentA,
         typename IterB,
         typename SentB>
RE_STD_CONSTEXPR
typename enable_if<
    internal::are_sized_ends<IterA, SentA, IterB, SentB>::value,
    iter_difference_t<IterB> >::type
operator-(
    const common_iterator<IterA, SentA>& _a,
    const common_iterator<IterB, SentB>& _b
)
{
    return static_cast<iter_difference_t<IterB> >(
        _a.holds_iterator()
            ? ( _b.holds_iterator() ? _a.iter() - _b.iter()
                                    : _a.iter() - _b.sent() )
            : ( _b.holds_iterator() ? _a.sent() - _b.iter()
                                    : iter_difference_t<IterB>(0) ));
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

namespace internal
{

    // common_traits_category
    //   struct: re_std's tag for a common_iterator's category: none here.
    template<typename Members>
    struct common_traits_category
    {};

    // common_traits_category<Members>
    //   struct: that, where it has one.
    template<typename Members>
        requires requires { typename Members::iterator_category; }
    struct common_traits_category<Members>
    {
        // iterator_category
        //   type: re_std's tag for Members::iterator_category.
        typedef typename translate_tag<
            typename Members::iterator_category>::type iterator_category;
    };

}  // internal

// iterator_traits<common_iterator<Iter, Sent>>
//   trait: the class's own member types, iterator_concept too, as std has them,
// the tags being re_std's.
template<input_iterator Iter,
         typename       Sent>
struct iterator_traits<common_iterator<Iter, Sent> >
    : internal::common_traits_category<internal::common_members<Iter> >
{
    // iterator_concept
    //   type: re_std's tag for that of the class.
    typedef typename internal::translate_tag<
        typename internal::common_members<Iter>::iterator_concept
    >::type iterator_concept;

    // value_type, difference_type, pointer, reference
    //   type: those of the class.
    typedef typename internal::common_members<Iter>::value_type value_type;
    typedef typename internal::common_members<Iter>::difference_type
        difference_type;
    typedef typename internal::common_members<Iter>::pointer    pointer;
    typedef typename internal::common_members<Iter>::reference  reference;
};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_COMMON_ITERATOR_HPP
