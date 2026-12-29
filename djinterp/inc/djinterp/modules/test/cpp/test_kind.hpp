/*******************************************************************************
* djinterp [test]                                                  test_kind.hpp
*
* Test kinds: the kind record, the kind set, and the queries that join them.
*   A kind says what a class of DTestObject is: the id it answers to, its rank
* in the tree, whether it is a leaf, a name, and its default options. Storing
* kinds, finding them, and asking them those questions live here together.
*
*   The kind record. A DTestKind is one test classification: its id, its rank
* in the tree, whether it is a leaf or an interior node, a name for a reader,
* and a pointer to default options it does not own. It is a plain aggregate,
* the value a kind set holds.
*
*   The kind set. A DTestKindSet wraps any container set_traits.hpp classifies
* as a set. The container holds whatever stands for a kind (DTestKind records,
* integer ids, string tags, enum values), and every set operation (lookup,
* insertion, erasure, iteration) is the container's; the wrapper keeps no kind
* data of its own.
*
*   The queries. find_kind, rank_of, is_leaf, is_interior, name_of,
* default_options and can_be_child_of resolve an id against a kind set, or
* against any range of DTestKind records. An id the set does not list falls
* back: the raw id is its rank, the node is a leaf, and it has no default
* options.
*
*   In the tree. A kind set is held beside the tree by whatever owns the walk,
* never as a node in it. When there is one, a DTestObject's DTestTypeId
* resolves through it: the kind's rank orders insertion, its is_leaf says
* whether the node may have children, and its default options cascade down.
*
*   No built-in kinds. This header defines no kinds; the vocabulary of test
* classifications is the user's. test_defaults.hpp has the framework's default
* set.
*
*   A DTestKindSet's container must be a set to set_traits.hpp: a concept
* enforces it from C++20, and a static_assert below it. C++17 or later, as
* closed_interval.hpp, which this header reaches, is; below it this header is
* empty.
*
* HOW TO USE
* ----------
*     DTestKindSet<std::vector<DTestKind>> kinds;
*
*     kinds.insert(make_test_kind(10,
*                                 "assertion",
*                                 0,
*                                 true));
*
*     const bool fits = can_be_child_of(kinds,
*                                       10,
*                                       20);
*
*   Describe a kind with make_test_kind, keep a set of them in a DTestKindSet,
* and ask structural questions with rank_of, is_leaf and can_be_child_of.
* test_defaults.hpp's default_test_kinds() is the framework's own set.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_kind.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.14
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE KIND RECORD
    ---------------
    1.  DTestKind
    2.  make_test_kind
2.  THE KIND SET
    ------------
    1.  has_set_contains
    2.  DTestKindSet
3.  RESOLVED QUERIES
    ----------------
    1.  find_kind
    2.  rank_of
    3.  is_leaf
    4.  is_interior
    5.  name_of
    6.  default_options
    7.  can_be_child_of
4.  STRUCTURAL DETECTION
    --------------------
    1.  is_test_kind_set
*/

#ifndef DJINTERP_TEST_KIND_HPP
#define DJINTERP_TEST_KIND_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but
// math/interval/closed_interval.hpp, which it reaches, needs C++17. Every
// level compiles first; a port down waits until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::false_type
#include <utility>      // std::declval, std::move
// djinterp
#include "../../../cpp/djinterp.hpp"           // framework root
#include "../../../cpp/meta/type_utility.hpp"  // void_t, clean_t
#include "../../../cpp/container/set/set.hpp"  // is_set_like
#include "./test_common.hpp"                   // DTestTypeId
#include "./test_options.hpp"                  // DTestOptionSet
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE KIND RECORD
//==============================================================================

// 1.1    DTestKind
//------------------------------------------------------------------------------
// DTestKind
//   struct: one test classification, an aggregate: the id a DTestObject of
// this kind carries, its rank in the tree, whether it is a leaf or an
// interior node, a name for a reader, and default options it does not own.
// It is the value a DTestKindSet holds, and has no behavior of its own.
//
//     DTestKind assertion = { 10, "assertion", 2, true, nullptr };
struct DTestKind
{
    DTestTypeId           id;               // the id it answers to
    const char*           name;             // for a reader; may be null
    re_std::uint16_t      rank;             // its rank in the tree
    bool                  is_leaf;          // `true`: it has no children
    const DTestOptionSet* default_options;  // not owned; may be null
};

// 1.2    make_test_kind
//------------------------------------------------------------------------------
/**
 * @brief Makes a DTestKind.
 *
 * @param[in] _id               the id it answers to.
 * @param[in] _name             a name for a reader; may be null.
 * @param[in] _rank             its rank in the tree.
 * @param[in] _is_leaf          `true` when it has no children.
 * @param[in] _default_options  its default options, not owned; may be null.
 * @return the kind.
 *
 * One aggregate initialization, so it stays a constant expression in C++11.
 */
D_CONSTEXPR_INLINE
DTestKind
make_test_kind(
    DTestTypeId           _id,
    const char*           _name,
    re_std::uint16_t      _rank,
    bool                  _is_leaf,
    const DTestOptionSet* _default_options = nullptr
) D_NOEXCEPT
{
    return DTestKind{ _id,
                      _name,
                      _rank,
                      _is_leaf,
                      _default_options };
}


//==============================================================================
// 2.  THE KIND SET
//==============================================================================

// 2.1    has_set_contains
//------------------------------------------------------------------------------
NS_INTERNAL

    // has_set_contains
    //   trait: true when Container has a contains(key_type) member, so
    // DTestKindSet::contains calls it; false, and contains falls back to
    // find().
    template<typename Container,
             typename = void>
    struct has_set_contains : std::false_type
    {};

    // has_set_contains specialization (Container has contains)
    //   trait: true when `Container::contains(key_type)` is well-formed.
    template<typename Container>
    struct has_set_contains<
        Container,
        void_t<decltype(std::declval<const Container&>().contains(
                   std::declval<const typename Container::key_type&>()))>>
        : std::true_type
    {};

NS_END  // internal

// 2.2    DTestKindSet
//------------------------------------------------------------------------------
// DTestKindSet
//   class: a set of kinds over any container set_traits.hpp classifies as a
// set (std::set, djinterp::container::set, the unordered and flat sets). It
// keeps no kind data of its own: storage, lookup, insertion, erasure and
// iteration are the container's.
//
//     DTestKindSet<djinterp::container::set<re_std::int32_t>> kinds;
//
//     kinds.insert(test_kind_assert);
template<typename SetContainer>
class DTestKindSet
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_STATIC_ASSERT((::djinterp::SetLike<SetContainer>),
                    "`SetContainer` must satisfy the set-like container "
                    "protocol (set_traits.hpp / set_concepts.hpp).");
#else
    D_STATIC_ASSERT((::djinterp::is_set_like<SetContainer>::value),
                    "`SetContainer` must satisfy the set-like container "
                    "protocol (set_traits.hpp).");
#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

public:
    // the container's own types
    using container_type = SetContainer;
    using key_type       = typename SetContainer::key_type;
    using value_type     = typename SetContainer::value_type;
    using size_type      = typename SetContainer::size_type;
    using iterator       = typename SetContainer::iterator;
    using const_iterator = typename SetContainer::const_iterator;

    // 2.2.1
    // Construction

    /**
     * @brief Makes an empty set, over a default-constructed container.
     */
    DTestKindSet() D_NOEXCEPT
        : m_set()
    {}

    /**
     * @brief Makes a set over a copy of `_set`.
     *
     * @param[in] _set  the container to copy.
     */
    explicit
    DTestKindSet(
        const container_type& _set
    )
        : m_set(_set)
    {}

    /**
     * @brief Makes a set over `_set`, moved in.
     *
     * @param[in,out] _set  the container to move from.
     */
    explicit
    DTestKindSet(
        container_type&& _set
    ) D_NOEXCEPT
        : m_set(static_cast<container_type&&>(_set))
    {}

    // 2.2.2
    // The container

    /**
     * @brief Gives the container.
     *
     * @return the container.
     */
    container_type& underlying() D_NOEXCEPT
    {
        return m_set;
    }

    /**
     * @brief Gives the container, read-only.
     *
     * @return the container.
     */
    const container_type& underlying() const D_NOEXCEPT
    {
        return m_set;
    }

    // 2.2.3
    // The set's surface

    /**
     * @brief Gives how many kinds the set holds.
     *
     * @return the count.
     */
    size_type size() const D_NOEXCEPT
    {
        return m_set.size();
    }

    /**
     * @brief Says whether the set holds no kinds.
     *
     * @return `true` when it is empty.
     */
    bool empty() const D_NOEXCEPT
    {
        return m_set.empty();
    }

    /**
     * @brief Removes every kind.
     */
    void clear()
    {
        m_set.clear();

        return;
    }

    /**
     * @brief Inserts a copy of `_value`.
     *
     * @param[in] _value  the kind.
     * @return what the container's insert returns.
     */
    auto insert(
        const value_type& _value
    ) -> decltype(std::declval<container_type&>().insert(_value))
    {
        return m_set.insert(_value);
    }

    /**
     * @brief Inserts `_value`, moved in.
     *
     * @param[in,out] _value  the kind to move from.
     * @return what the container's insert returns.
     */
    auto insert(
        value_type&& _value
    ) -> decltype(std::declval<container_type&>().insert(std::move(_value)))
    {
        return m_set.insert(static_cast<value_type&&>(_value));
    }

    /**
     * @brief Erases the kind with key `_key`.
     *
     * @param[in] _key  the key.
     * @return what the container's erase returns.
     */
    auto erase(
        const key_type& _key
    ) -> decltype(std::declval<container_type&>().erase(_key))
    {
        return m_set.erase(_key);
    }

    /**
     * @brief Finds the kind with key `_key`.
     *
     * @param[in] _key  the key.
     * @return an iterator to it, or end() when it is absent.
     */
    iterator find(
        const key_type& _key
    )
    {
        return m_set.find(_key);
    }

    /**
     * @brief Finds the kind with key `_key`, read-only.
     *
     * @param[in] _key  the key.
     * @return an iterator to it, or end() when it is absent.
     */
    const_iterator find(
        const key_type& _key
    ) const
    {
        return m_set.find(_key);
    }

    /**
     * @brief Says whether the set holds the kind with key `_key`.
     *
     * @param[in] _key  the key.
     * @return `true` when it does.
     *
     * Calls the container's contains when it has one, and find otherwise.
     */
    bool contains(
        const key_type& _key
    ) const
    {
        return m_contains(_key,
                          typename internal::has_set_contains<
                              container_type>::type{});
    }

    // 2.2.4
    // Iteration

    /**
     * @brief Gives an iterator to the first kind.
     *
     * @return the iterator.
     */
    iterator begin() D_NOEXCEPT
    {
        return m_set.begin();
    }

    /**
     * @brief Gives an iterator to the first kind, read-only.
     *
     * @return the iterator.
     */
    const_iterator begin() const D_NOEXCEPT
    {
        return m_set.begin();
    }

    /**
     * @brief Gives the iterator past the last kind.
     *
     * @return the iterator.
     */
    iterator end() D_NOEXCEPT
    {
        return m_set.end();
    }

    /**
     * @brief Gives the iterator past the last kind, read-only.
     *
     * @return the iterator.
     */
    const_iterator end() const D_NOEXCEPT
    {
        return m_set.end();
    }

    /**
     * @brief Gives a read-only iterator to the first kind.
     *
     * @return the iterator.
     */
    const_iterator cbegin() const D_NOEXCEPT
    {
        return m_set.begin();
    }

    /**
     * @brief Gives the read-only iterator past the last kind.
     *
     * @return the iterator.
     */
    const_iterator cend() const D_NOEXCEPT
    {
        return m_set.end();
    }

private:
    // 2.2.5
    // contains, by the container's means

    /**
     * @brief contains, for a container with its own.
     *
     * @param[in] _key      the key.
     * @param[in] _has_own  the overload's tag.
     * @return `true` when the container holds it.
     */
    bool m_contains(
        const key_type& _key,
        std::true_type  _has_own
    ) const
    {
        static_cast<void>(_has_own);

        return m_set.contains(_key);
    }

    /**
     * @brief contains, by find, for a container without its own.
     *
     * @param[in] _key      the key.
     * @param[in] _has_own  the overload's tag.
     * @return `true` when the container holds it.
     */
    bool m_contains(
        const key_type& _key,
        std::false_type _has_own
    ) const
    {
        static_cast<void>(_has_own);

        return (m_set.find(_key) != m_set.end());
    }

    container_type m_set;  // the kinds
};


//==============================================================================
// 3.  RESOLVED QUERIES
//==============================================================================
//   each resolves a DTestTypeId against Kinds: any range of DTestKind records
// with a const_iterator, begin() and end() (a DTestKindSet, a
// std::vector<DTestKind>). Lookup is a linear scan by id, and the first match
// wins, as the retired registry's was.

// 3.1    find_kind
//------------------------------------------------------------------------------
/**
 * @brief Finds the kind whose id is `_id`.
 *
 * @param[in] _kinds  the kinds.
 * @param[in] _id     the id.
 * @return the first kind with it, or nullptr when there is none.
 */
template<typename Kinds>
const DTestKind*
find_kind(
    const Kinds& _kinds,
    DTestTypeId  _id
)
{
    typename Kinds::const_iterator it  = _kinds.begin();
    typename Kinds::const_iterator end = _kinds.end();

    // the first kind with the id wins
    for (; it != end; ++it)
    {
        if (it->id == _id)
        {
            return &(*it);
        }
    }

    return nullptr;
}

// 3.2    rank_of
//------------------------------------------------------------------------------
/**
 * @brief Gives the rank of the kind with id `_id`.
 *
 * @param[in] _kinds  the kinds.
 * @param[in] _id     the id.
 * @return the kind's rank; for an id the kinds lack, the id itself, as a
 *         re_std::uint16_t.
 */
template<typename Kinds>
re_std::uint16_t
rank_of(
    const Kinds& _kinds,
    DTestTypeId  _id
)
{
    const DTestKind* k = find_kind(_kinds,
                                   _id);

    // a listed kind gives its rank
    if (k)
    {
        return k->rank;
    }

    return static_cast<re_std::uint16_t>(_id);
}

// 3.3    is_leaf
//------------------------------------------------------------------------------
/**
 * @brief Says whether the kind with id `_id` is a leaf.
 *
 * @param[in] _kinds  the kinds.
 * @param[in] _id     the id.
 * @return `true` when it is a leaf, or the kinds lack the id.
 */
template<typename Kinds>
bool
is_leaf(
    const Kinds& _kinds,
    DTestTypeId  _id
)
{
    const DTestKind* k = find_kind(_kinds,
                                   _id);

    // a listed kind says
    if (k)
    {
        return k->is_leaf;
    }

    return true;
}

// 3.4    is_interior
//------------------------------------------------------------------------------
/**
 * @brief Says whether the kind with id `_id` is an interior node: the
 *        complement of is_leaf.
 *
 * @param[in] _kinds  the kinds.
 * @param[in] _id     the id.
 * @return `true` when it is listed and not a leaf.
 */
template<typename Kinds>
bool
is_interior(
    const Kinds& _kinds,
    DTestTypeId  _id
)
{
    return !is_leaf(_kinds,
                    _id);
}

// 3.5    name_of
//------------------------------------------------------------------------------
/**
 * @brief Gives the name of the kind with id `_id`.
 *
 * @param[in] _kinds  the kinds.
 * @param[in] _id     the id.
 * @return its name, or nullptr when the kinds lack the id.
 */
template<typename Kinds>
const char*
name_of(
    const Kinds& _kinds,
    DTestTypeId  _id
)
{
    const DTestKind* k = find_kind(_kinds,
                                   _id);

    // a listed kind gives its name
    if (k)
    {
        return k->name;
    }

    return nullptr;
}

// 3.6    default_options
//------------------------------------------------------------------------------
/**
 * @brief Gives the default options of the kind with id `_id`.
 *
 * @param[in] _kinds  the kinds.
 * @param[in] _id     the id.
 * @return its options, or nullptr when the kinds lack the id or the kind has
 *         none.
 */
template<typename Kinds>
const DTestOptionSet*
default_options(
    const Kinds& _kinds,
    DTestTypeId  _id
)
{
    const DTestKind* k = find_kind(_kinds,
                                   _id);

    // a listed kind gives its options
    if (k)
    {
        return k->default_options;
    }

    return nullptr;
}

// 3.7    can_be_child_of
//------------------------------------------------------------------------------
/**
 * @brief Says whether a node of kind `_child_id` may be a child of one of
 *        kind `_parent_id`.
 *
 * @param[in] _kinds      the kinds.
 * @param[in] _child_id   the child's id.
 * @param[in] _parent_id  the parent's id.
 * @return `true` when the child's rank is at most the parent's.
 *
 * Both ranks resolve through the kinds, so an unlisted id is its own rank.
 */
template<typename Kinds>
bool
can_be_child_of(
    const Kinds& _kinds,
    DTestTypeId  _child_id,
    DTestTypeId  _parent_id
)
{
    const re_std::uint16_t child_rank  = rank_of(_kinds,
                                                 _child_id);
    const re_std::uint16_t parent_rank = rank_of(_kinds,
                                                 _parent_id);

    return (child_rank <= parent_rank);
}


//==============================================================================
// 4.  STRUCTURAL DETECTION
//==============================================================================

// 4.1    is_test_kind_set
//------------------------------------------------------------------------------
NS_INTERNAL

    // is_test_kind_set_instantiation
    //   trait: true when Type is an instantiation of DTestKindSet.
    template<typename Type>
    struct is_test_kind_set_instantiation : std::false_type
    {};

    // is_test_kind_set_instantiation specialization (a DTestKindSet)
    //   trait: true for DTestKindSet<SetContainer>.
    template<typename SetContainer>
    struct is_test_kind_set_instantiation<DTestKindSet<SetContainer>>
        : std::true_type
    {};

NS_END  // internal

// is_test_kind_set
//   trait: true when Type, cv and reference qualifiers aside, is an
// instantiation of DTestKindSet.
template<typename Type>
struct is_test_kind_set
    : internal::is_test_kind_set_instantiation<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_test_kind_set_v
    //   value: is_test_kind_set's value, as a variable template.
    template<typename Type>
    constexpr bool is_test_kind_set_v =
        is_test_kind_set<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_KIND_HPP
