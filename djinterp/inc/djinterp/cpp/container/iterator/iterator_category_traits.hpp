/*******************************************************************************
* djinterp [container]                              iterator_category_traits.hpp
*
* The traversal strength a container's iterator grants.
*   The category refinement of the iterability axis: given an iterable
* container, what traversal strength does its iterator grant? Where
* iterable_container_traits answers whether a begin()/end() traversal exists
* (and in which mode), this reads the category of that traversal - forward,
* bidirectional, or random-access - and whether the storage is contiguous (a
* data() accessor).
*   The category is that of the container's begin() iterator, taken through
* std::iterator_traits so a pointer iterator (as std::array yields) resolves to
* random-access. The probe is gated on iterability, so the category is never
* extracted from a non-iterator - std::iterator_traits<void> is ill-formed
* before C++17, and the gate keeps it from ever being named.
*   These are the signals the sequential-layout classification consumes (see
* ordered_container.hpp): contiguous storage, a random-access iterator, and so
* on distinguish an array from a deque from a list. The category strengthens
* down a chain - random-access implies bidirectional implies forward - which the
* DIteratorCategoryKind summary reports as the strongest satisfied.
*   Portability. C++11 baseline; `_v` companions degrade with the language as
* the rest do.
*
* HOW TO USE
* ----------
*   Include it and ask is_forward_iterable, is_bidirectional_iterable,
* is_random_access_iterable or is_contiguous_iterable, or read
* iterator_category_of_t<C>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/iterator/iterator_category_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CATEGORY DETECTION (gated on iterability)
    -----------------------------------------
2.  STORAGE-SHAPE SIGNALS
    ---------------------
3.  CATEGORY SUMMARY
    ----------------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_CATEGORY_TRAITS_HPP
#define DJINTERP_CONTAINER_ITERATOR_CATEGORY_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <iterator>     // std::begin, std::bidirectional_iterator_tag
#include <type_traits>  // std::integral_constant, std::false_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                       // framework root
#include "../../meta/trait_detect.hpp"              // D_TYPE_TRAIT_* detection
                                                    // macros
#include "../traits/iterable_container_traits.hpp"  // is_iterable_container
                                                    // (the gate)


NS_DJINTERP


//==============================================================================
// 1.  CATEGORY DETECTION (gated on iterability)
//==============================================================================

NS_INTERNAL

    // begin_iterator_helper
    //   helper: the iterator type a container's begin() yields. Named only
    // where the container is iterable, so begin() is known to exist.
    template<typename Container>
    struct begin_iterator_helper
    {
        using type = decltype(std::begin(std::declval<clean_t<Container>&>()));
    };

    // iter_category_helper
    //   helper: the iterator_category of an iterator, via std::iterator_traits
    // (so a raw pointer resolves to random-access).
    template<typename Iter>
    struct iter_category_helper
    {
        using type =
            typename std::iterator_traits<Iter>::iterator_category;
    };

    // category_derives_helper
    //   helper: for an ITERABLE container, whether its iterator's category
    // derives from Tag. The default (non-iterable) is false and instantiates
    // neither of the above, keeping std::iterator_traits away from a void
    // iterator.
    template<typename Container,
             typename Tag,
             bool     Iterable =
                 is_iterable_container<clean_t<Container>>::value>
    struct category_derives_helper : std::false_type
    {};

    template<typename Container,
             typename Tag>
    struct category_derives_helper<Container, Tag, true>
        : std::is_base_of<Tag,
              typename iter_category_helper<
                  typename begin_iterator_helper<Container>::type>::type>
    {};

NS_END  // internal

// is_forward_iterable
//   trait: true iff the container's iterator is (at least) a forward iterator.
template<typename Type>
struct is_forward_iterable
    : internal::category_derives_helper<Type, std::forward_iterator_tag>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_forward_iterable)

// is_bidirectional_iterable
//   trait: true iff the container's iterator is (at least) bidirectional.
template<typename Type>
struct is_bidirectional_iterable
    : internal::category_derives_helper<Type, std::bidirectional_iterator_tag>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_bidirectional_iterable)

// is_random_access_iterable
//   trait: true iff the container's iterator is random-access.
template<typename Type>
struct is_random_access_iterable
    : internal::category_derives_helper<Type, std::random_access_iterator_tag>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_random_access_iterable)


//==============================================================================
// 2.  STORAGE-SHAPE SIGNALS
//==============================================================================

// has_data_accessor
//   trait: detects a data() accessor - the mark of contiguous storage.
D_TYPE_TRAIT_TRUE(has_data_accessor,
    decltype(std::declval<const clean_t<Type>&>().data()))

// is_contiguous_iterable
//   trait: true iff the container is random-access AND exposes contiguous
// storage through data() - the strongest traversal an in-memory sequence can
// offer.
template<typename Type>
struct is_contiguous_iterable
    : std::integral_constant<bool,
            has_data_accessor<clean_t<Type>>::value
         && is_random_access_iterable<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_contiguous_iterable)


//==============================================================================
// 3.  CATEGORY SUMMARY
//==============================================================================

// DIteratorCategoryKind
//   enum: the strongest category a container's iterator satisfies.
enum class DIteratorCategoryKind
{
    none,           // not iterable
    input,          // iterable, but weaker than forward
    forward,        // forward
    bidirectional,  // bidirectional
    random_access   // random-access
};

// iterator_category_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
iterator_category_name(
    DIteratorCategoryKind _k
) noexcept
{
    return ( _k == DIteratorCategoryKind::none          ? "none"
           : _k == DIteratorCategoryKind::input         ? "input"
           : _k == DIteratorCategoryKind::forward       ? "forward"
           : _k == DIteratorCategoryKind::bidirectional ? "bidirectional"
           :                                               "random_access" );
}

// iterator_category_of
//   trait: classifies a container by the strongest category its iterator meets.
template<typename Type>
struct iterator_category_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DIteratorCategoryKind value =
        ( !is_iterable_container<clean_type>::value )
              ? DIteratorCategoryKind::none
      : (  is_random_access_iterable<clean_type>::value )
              ? DIteratorCategoryKind::random_access
      : (  is_bidirectional_iterable<clean_type>::value )
              ? DIteratorCategoryKind::bidirectional
      : (  is_forward_iterable<clean_type>::value )
              ? DIteratorCategoryKind::forward
      :         DIteratorCategoryKind::input;

    using type = std::integral_constant<DIteratorCategoryKind, value>;
};

// iterator_category_of_t / iterator_category_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of iterator_category_of.
template<typename Type>
using iterator_category_of_t = typename iterator_category_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DIteratorCategoryKind iterator_category_of_v =
        iterator_category_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DIteratorCategoryKind iterator_category_of_v =
        iterator_category_of<Type>::value;
#endif

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_CATEGORY_TRAITS_HPP
