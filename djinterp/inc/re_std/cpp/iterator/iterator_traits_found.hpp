/*******************************************************************************
* djinterp [re_std]                                    iterator_traits_found.hpp
*
* what C++20's iterator_traits works out of an iterator that names too little:
*   Up to C++17 an iterator has to name all five member types. From C++20 one
* that names none is an iterator all the same, if it does what one does, and
* iterator_traits works the five out: value and difference from
* indirectly_readable_traits and incrementable_traits, the reference from *it,
* the pointer from it->, and the category from what it can do, by the old rules,
* where a forward iterator's * gives a reference.
*
*   An iterator that can only be written through gets output_iterator_tag, and
* void for the others.
*
* HOW TO USE
* ----------
*   Include it from iterator_traits.hpp, which gives a program what is found.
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
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/iterator/iterator_traits_found.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_TRAITS_FOUND_HPP
#define RE_STD_ITERATOR_TRAITS_FOUND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../concepts/constructible_from.hpp"   // constructible_from
#include "../concepts/convertible_to.hpp"       // convertible_to
#include "../concepts/copyable.hpp"             // copyable
#include "../concepts/equality_comparable.hpp"  // equality_comparable
#include "../concepts/same_as.hpp"              // same_as
#include "../concepts/signed_integral.hpp"      // signed_integral
#include "../concepts/totally_ordered.hpp"      // totally_ordered
#include "../type_traits/common_reference.hpp"  // common_reference
#include "../type_traits/is_reference.hpp"      // is_reference
#include "../type_traits/remove_cvref.hpp"      // remove_cvref
#include "../type_traits/remove_pointer.hpp"    // remove_pointer
#include "../utility/declval.hpp"               // declval
#include "./bidirectional_iterator_tag.hpp"     // bidirectional_iterator_tag
#include "./forward_iterator_tag.hpp"           // forward_iterator_tag
#include "./incrementable_traits.hpp"           // incrementable_traits
#include "./indirectly_readable_traits.hpp"     // indirectly_readable_traits
#include "./input_iterator_tag.hpp"             // input_iterator_tag
#include "./output_iterator_tag.hpp"            // output_iterator_tag
#include "./random_access_iterator_tag.hpp"     // random_access_iterator_tag


namespace re_std
{

namespace internal
{

    // to_refer_to
    //   type: Type&, which void has none of: a value that can be referred to.
    template<typename Type>
    using to_refer_to = Type&;

    // referable
    //   concept: whether a value can be referred to: any but void's.
    template<typename Type>
    concept referable = requires { typename to_refer_to<Type>; };

    // old_iterator
    //   concept: an iterator by C++17's rules: it is copied, dereferenced and
    // stepped.
    template<typename Iter>
    concept old_iterator
        =  copyable<Iter>
        && requires(Iter _it)
           {
               { *_it } -> referable;
               { ++_it } -> same_as<Iter&>;
               { *_it++ } -> referable;
           };

    // old_input_iterator
    //   concept: one that is read through, by the same rules.
    template<typename Iter>
    concept old_input_iterator
        =  old_iterator<Iter>
        && equality_comparable<Iter>
        && requires(Iter _it)
           {
               typename incrementable_traits<Iter>::difference_type;
               typename indirectly_readable_traits<Iter>::value_type;
               typename common_reference<
                   decltype(*re_std::declval<Iter&>())&&,
                   typename indirectly_readable_traits<Iter>::value_type&
               >::type;
               typename common_reference<
                   decltype(*_it++)&&,
                   typename indirectly_readable_traits<Iter>::value_type&
               >::type;
               requires signed_integral<
                   typename incrementable_traits<Iter>::difference_type>;
           };

    // old_forward_iterator
    //   concept: one that may go the same way again, and whose * gives a
    // reference to a value.
    template<typename Iter>
    concept old_forward_iterator
        =  old_input_iterator<Iter>
        && constructible_from<Iter>
        && is_reference<decltype(*re_std::declval<Iter&>())>::value
        && same_as<
               typename remove_cvref<
                   decltype(*re_std::declval<Iter&>())>::type,
               typename indirectly_readable_traits<Iter>::value_type>
        && requires(Iter _it)
           {
               { _it++ } -> convertible_to<const Iter&>;
               { *_it++ } -> same_as<decltype(*re_std::declval<Iter&>())>;
           };

    // old_bidirectional_iterator
    //   concept: one that goes back as well.
    template<typename Iter>
    concept old_bidirectional_iterator
        =  old_forward_iterator<Iter>
        && requires(Iter _it)
           {
               { --_it } -> same_as<Iter&>;
               { _it-- } -> convertible_to<const Iter&>;
               { *_it-- } -> same_as<decltype(*re_std::declval<Iter&>())>;
           };

    // old_random_access_iterator
    //   concept: one that goes any distance in a step.
    template<typename Iter>
    concept old_random_access_iterator
        =  old_bidirectional_iterator<Iter>
        && totally_ordered<Iter>
        && requires(Iter _it,
                    typename incrementable_traits<Iter>::difference_type _n)
           {
               { _it += _n } -> same_as<Iter&>;
               { _it -= _n } -> same_as<Iter&>;
               { _it + _n } -> same_as<Iter>;
               { _n + _it } -> same_as<Iter>;
               { _it - _n } -> same_as<Iter>;
               { _it - _it } -> same_as<decltype(_n)>;
               { _it[_n] } -> convertible_to<
                                  decltype(*re_std::declval<Iter&>())>;
           };

    // found_reference
    //   trait: the reference that an iterator names, or what its * gives.
    template<typename Iter>
    struct found_reference
    {
        // type
        //   type: what * gives.
        typedef decltype(*re_std::declval<Iter&>()) type;
    };

    // found_reference<Iter>
    //   trait: the one named.
    template<typename Iter>
        requires requires { typename Iter::reference; }
    struct found_reference<Iter>
    {
        // type
        //   type: Iter::reference.
        typedef typename Iter::reference type;
    };

    // found_pointer
    //   trait: the pointer that an iterator names, or what its -> gives, or
    // void.
    template<typename Iter>
    struct found_pointer
    {
        // type
        //   type: void.
        typedef void type;
    };

    // found_pointer<Iter>
    //   trait: what -> gives.
    template<typename Iter>
        requires (!requires { typename Iter::pointer; })
              && requires(Iter& _it) { _it.operator->(); }
    struct found_pointer<Iter>
    {
        // type
        //   type: that of it.operator->().
        typedef decltype(re_std::declval<Iter&>().operator->()) type;
    };

    // found_pointer<Iter>
    //   trait: the one named.
    template<typename Iter>
        requires requires { typename Iter::pointer; }
    struct found_pointer<Iter>
    {
        // type
        //   type: Iter::pointer.
        typedef typename Iter::pointer type;
    };

    // found_difference
    //   trait: the difference type of an iterator that is only written
    // through: void, which it may have.
    template<typename Iter>
    struct found_difference
    {
        // type
        //   type: void.
        typedef void type;
    };

    // found_difference<Iter>
    //   trait: or what incrementable_traits has.
    template<typename Iter>
        requires requires
        {
            typename incrementable_traits<Iter>::difference_type;
        }
    struct found_difference<Iter>
    {
        // type
        //   type: that.
        typedef typename incrementable_traits<Iter>::difference_type type;
    };

    // named_pointer
    //   trait: the pointer that an iterator names, or void.
    template<typename Iter>
    struct named_pointer
    {
        // type
        //   type: void.
        typedef void type;
    };

    // named_pointer<Iter>
    //   trait: the one named.
    template<typename Iter>
        requires requires { typename Iter::pointer; }
    struct named_pointer<Iter>
    {
        // type
        //   type: Iter::pointer.
        typedef typename Iter::pointer type;
    };

    /**
     * @brief Finds the category of an iterator that names none. Declared alone,
     *        for the type of its result.
     *
     * @return a tag: of what the iterator proves to be.
     */
    template<typename Iter>
    constexpr
    auto
    found_category()
    {
        if constexpr (requires { typename Iter::iterator_category; })
        {
            return static_cast<typename Iter::iterator_category*>(nullptr);
        }
        else if constexpr (old_random_access_iterator<Iter>)
        {
            return static_cast<random_access_iterator_tag*>(nullptr);
        }
        else if constexpr (old_bidirectional_iterator<Iter>)
        {
            return static_cast<bidirectional_iterator_tag*>(nullptr);
        }
        else if constexpr (old_forward_iterator<Iter>)
        {
            return static_cast<forward_iterator_tag*>(nullptr);
        }
        else
        {
            return static_cast<input_iterator_tag*>(nullptr);
        }
    }

    // worked_out_category
    //   trait: the category that is worked out: void, of what is no iterator.
    template<typename Iter>
    struct worked_out_category
    {
        // type
        //   type: void.
        typedef void type;
    };

    // worked_out_category<Iter>
    //   trait: output_iterator_tag, of one that can only be written through.
    template<old_iterator Iter>
    struct worked_out_category<Iter>
    {
        // type
        //   type: output_iterator_tag.
        typedef output_iterator_tag type;
    };

    // worked_out_category<Iter>
    //   trait: that of one that is read through.
    template<old_input_iterator Iter>
    struct worked_out_category<Iter>
        : remove_pointer<decltype(internal::found_category<Iter>())>
    {};

    // iter_traits_worked_out
    //   trait: the five member types of an iterator that does not name them:
    // none, of what is no iterator.
    template<typename Iter>
    struct iter_traits_worked_out
    {};

    // iter_traits_worked_out<Iter>
    //   trait: those of one that can only be written through.
    template<old_iterator Iter>
    struct iter_traits_worked_out<Iter>
    {
        // iterator_category
        //   type: output_iterator_tag.
        typedef output_iterator_tag iterator_category;

        // value_type
        //   type: void.
        typedef void value_type;

        // difference_type
        //   type: what incrementable_traits has, or void.
        typedef typename found_difference<Iter>::type difference_type;

        // pointer
        //   type: void.
        typedef void pointer;

        // reference
        //   type: void.
        typedef void reference;
    };

    // iter_traits_worked_out<Iter>
    //   trait: those of one that is read through.
    template<old_input_iterator Iter>
    struct iter_traits_worked_out<Iter>
    {
        // iterator_category
        //   type: the one it names, or that of what it can do.
        typedef typename worked_out_category<Iter>::type iterator_category;

        // value_type
        //   type: what indirectly_readable_traits has.
        typedef typename indirectly_readable_traits<Iter>::value_type
            value_type;

        // difference_type
        //   type: what incrementable_traits has.
        typedef typename incrementable_traits<Iter>::difference_type
            difference_type;

        // pointer
        //   type: the one it names, or what -> gives, or void.
        typedef typename found_pointer<Iter>::type pointer;

        // reference
        //   type: the one it names, or what * gives.
        typedef typename found_reference<Iter>::type reference;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_ITERATOR_TRAITS_FOUND_HPP
