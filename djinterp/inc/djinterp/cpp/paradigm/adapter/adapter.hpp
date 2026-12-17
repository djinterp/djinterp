/*******************************************************************************
* djinterp [paradigm]                                                adapter.hpp
*
* The adapter pattern: object, class, interface, function and view adaptation.
*   A comprehensive, abstract, version-portable foundation for the adapter
* pattern, supporting several adaptation strategies - object (composition),
* class (inheritance), interface (CRTP), function (callable transform), and view
* (non-owning projection) - all decoupled from any specific interface or
* container.
*   Design. The module is organized in four layers:
*     1. traits - SFINAE-based detection of adaptable relationships between
*        types: compatible value types, invocable mappings, structural
*        interface overlap.
*     2. core - adapter bases parameterized on ownership and delegation
*        policy: object_adapter (composition), class_adapter (MI),
*        interface_adapter (CRTP).
*     3. function adapters - callable wrappers that transform signatures,
*        argument order, return types, or arity.
*     4. view adapters - non-owning projections that present one type's
*        interface through another's lens without copying data.
*   Portability:
*   - C++11  : object_adapter, class_adapter, interface_adapter,
*              function_adapter, adapted_ref, adaptation traits
*   - C++14  : generic lambda support in make_adapter, auto return
*   - C++17  : if constexpr dispatch, deduction guides, CTAD
*   - C++20  : concept-constrained adapters, adaptable_to concept
*
* HOW TO USE
* ----------
*   Include it, wrap the adaptee in the adapter that fits - object_adapter to
* hold it, class_adapter to inherit it, interface_adapter to project an
* interface by CRTP, function_adapter to reshape a call, adapted_ref to view it
* without a copy - or let make_adapter choose; the traits say ahead of time
* whether two types adapt.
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
* path:      /inc/djinterp/cpp/paradigm/adapter/adapter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.09
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION & FEATURE GATES
    -----------------------------
    1.  D_ADAPTER_HAS_IF_CONSTEXPR
    2.  D_ADAPTER_HAS_CONCEPTS
    3.  D_ADAPTER_HAS_DEDUCTION_GUIDES
2.  OWNERSHIP POLICIES
    ------------------
    1.  DByReference
    2.  DByPointer
    3.  DByValue
    4.  DBySharedPtr
    5.  DByUniquePtr
3.  ADAPTATION TRAITS
    -----------------
    1.  Structural probes
    2.  Value type compatibility
    3.  Invocable mapping
4.  OBJECT ADAPTER (C++11+)
    -----------------------
    1.  DObjectAdapter
5.  CLASS ADAPTER (C++11+)
    ----------------------
    1.  DClassAdapter
6.  INTERFACE ADAPTER - CRTP (C++11+)
    ---------------------------------
    1.  DInterfaceAdapter
7.  METHOD FORWARDING POLICIES
    --------------------------
    1.  DForwardAsIs
    2.  DForwardWithTransform
8.  FUNCTION ADAPTERS (C++11+)
    --------------------------
    1.  DFunctionAdapter
    2.  DResultAdapter
    3.  DArgumentAdapter
    4.  DComposeAdapter
9.  VIEW ADAPTERS (C++11+)
    ----------------------
    1.  DAdaptedRef
    2.  DAdaptedConstRef
    3.  DAdaptedView
10. CONVENIENCE FACTORIES (C++14+)
    ------------------------------
    1.  make_object_adapter
    2.  make_function_adapter
    3.  make_adapted_ref
11. CONCEPT-CONSTRAINED ADAPTERS (C++20+)
    -------------------------------------
    1.  adaptable_to (concept)
    2.  adapter_for (concept)
    3.  function_adaptable (concept)
*/

#ifndef DJINTERP_PARADIGM_ADAPTER_HPP
#define DJINTERP_PARADIGM_ADAPTER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::decay, std::true_type, std::is_convertible
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_utility.hpp"  // clean_t
#include "../../meta/type_traits.hpp"   // D_VOID_T, through trait_detect.hpp
// re_std
#include "../../../../re_std/cpp/utility/make_integer_sequence.hpp"  // re_std's index sequences

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <memory>   // std::shared_ptr, std::unique_ptr
    #include <utility>  // std::move, std::forward, std::pair
#endif

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <tuple>  // std::get, std::make_tuple
#endif


//==============================================================================
// 1.  CONFIGURATION & FEATURE GATES
//==============================================================================

// 1.1    D_ADAPTER_HAS_IF_CONSTEXPR
//------------------------------------------------------------------------------
// D_ADAPTER_HAS_IF_CONSTEXPR
//   macro: 1 if if-constexpr dispatch is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_ADAPTER_HAS_IF_CONSTEXPR 1
#else
    #define D_ADAPTER_HAS_IF_CONSTEXPR 0
#endif

// 1.2    D_ADAPTER_HAS_CONCEPTS
//------------------------------------------------------------------------------
// D_ADAPTER_HAS_CONCEPTS
//   macro: 1 if concepts are available (C++20+).
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_ADAPTER_HAS_CONCEPTS 1
#else
    #define D_ADAPTER_HAS_CONCEPTS 0
#endif

// 1.3    D_ADAPTER_HAS_DEDUCTION_GUIDES
//------------------------------------------------------------------------------
// D_ADAPTER_HAS_DEDUCTION_GUIDES
//   macro: 1 if class template argument deduction is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_ADAPTER_HAS_DEDUCTION_GUIDES 1
#else
    #define D_ADAPTER_HAS_DEDUCTION_GUIDES 0
#endif

NS_DJINTERP

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  OWNERSHIP POLICIES
//==============================================================================

// Ownership policies control how the adapter holds a reference to the
// adaptee. Each policy provides:
//   using stored_type    - the internal storage type
//   using reference_type - what access() returns (lvalue ref)
//   static reference_type access(stored_type&)
//   static const reference_type access(const stored_type&)  [const]

// 2.1    DByReference
//------------------------------------------------------------------------------
// DByReference
//   policy: stores a raw reference to the adaptee. Zero overhead,
// non-owning. The adaptee must outlive the adapter.
struct DByReference
{
    template<typename Adaptee>
    struct storage
    {
        using stored_type    = Adaptee&;
        using reference_type = Adaptee&;

        // access
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in] _s  the storage.
         * @return the reference stored.
         */
        static D_CONSTEXPR_INLINE
        reference_type access(
            stored_type _s
        ) noexcept
        {
            return _s;
        }
    };
};

// old name, until 0.9.0-rc.1
using by_reference = DByReference;

// 2.2    DByPointer
//------------------------------------------------------------------------------
// DByPointer
//   policy: stores a raw pointer to the adaptee. Nullable,
// non-owning.
struct DByPointer
{
    template<typename Adaptee>
    struct storage
    {
        using stored_type    = Adaptee*;
        using reference_type = Adaptee&;

        // access
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in] _s  the storage.
         * @return the pointee.
         */
        static D_CONSTEXPR_INLINE
        reference_type access(
            stored_type _s
        ) noexcept
        {
            return *_s;
        }
    };
};

// old name, until 0.9.0-rc.1
using by_pointer = DByPointer;

// 2.3    DByValue
//------------------------------------------------------------------------------
// DByValue
//   policy: stores the adaptee by value (owning copy). The adapter
// owns the adaptee and its lifetime.
struct DByValue
{
    template<typename Adaptee>
    struct storage
    {
        using stored_type    = Adaptee;
        using reference_type = Adaptee&;

        // access
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in,out] _s  the storage.
         * @return the value stored.
         */
        static D_CONSTEXPR_INLINE
        reference_type access(
            stored_type& _s
        ) noexcept
        {
            return _s;
        }

        // access (const)
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in] _s  the storage.
         * @return the value stored.
         */
        static D_CONSTEXPR_INLINE
        const Adaptee& access(
            const stored_type& _s
        ) noexcept
        {
            return _s;
        }
    };
};

// old name, until 0.9.0-rc.1
using by_value = DByValue;

// 2.4    DBySharedPtr
//------------------------------------------------------------------------------
// DBySharedPtr
//   policy: stores the adaptee via std::shared_ptr. Shared
// ownership with reference counting.
struct DBySharedPtr
{
    template<typename Adaptee>
    struct storage
    {
        using stored_type    = std::shared_ptr<Adaptee>;
        using reference_type = Adaptee&;

        // access
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in,out] _s  the storage.
         * @return the pointee.
         */
        static
        reference_type access(
            stored_type& _s
        ) noexcept
        {
            return *_s;
        }

        // access (const)
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in] _s  the storage.
         * @return the pointee.
         */
        static D_CONSTEXPR_INLINE
        const Adaptee& access(
            const stored_type& _s
        ) noexcept
        {
            return *_s;
        }
    };
};

// old name, until 0.9.0-rc.1
using by_shared_ptr = DBySharedPtr;

// 2.5    DByUniquePtr
//------------------------------------------------------------------------------
// DByUniquePtr
//   policy: stores the adaptee via std::unique_ptr. Exclusive
// ownership; the adapter is move-only.
struct DByUniquePtr
{
    template<typename Adaptee>
    struct storage
    {
        using stored_type    = std::unique_ptr<Adaptee>;
        using reference_type = Adaptee&;

        // access
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in,out] _s  the storage.
         * @return the pointee.
         */
        static
        reference_type access(
            stored_type& _s
        ) noexcept
        {
            return *_s;
        }

        // access (const)
        /**
         * @brief The adaptee the storage holds.
         *
         * @param[in] _s  the storage.
         * @return the pointee.
         */
        static D_CONSTEXPR_INLINE
        const Adaptee& access(
            const stored_type& _s
        ) noexcept
        {
            return *_s;
        }
    };
};

// old name, until 0.9.0-rc.1
using by_unique_ptr = DByUniquePtr;


//==============================================================================
// 3.  ADAPTATION TRAITS
//==============================================================================

NS_INTERNAL

    // 3.1    Structural probes
    //--------------------------------------------------------------------------

    // has_value_type
    //   trait: detects T::value_type.
    template<typename T,
             typename = void>
    struct has_value_type : std::false_type
    {};

    template<typename T>
    struct has_value_type<T, D_VOID_T<typename T::value_type>>
        : std::true_type
    {};

    // has_size_method
    //   trait: detects T::size().
    template<typename T,
             typename = void>
    struct has_size_method : std::false_type
    {};

    template<typename T>
    struct has_size_method<T, D_VOID_T<
        decltype(std::declval<const T>().size())
    >> : std::true_type
    {};

    // has_begin_end
    //   trait: detects T::begin() and T::end().
    template<typename T,
             typename = void>
    struct has_begin_end : std::false_type
    {};

    template<typename T>
    struct has_begin_end<T, D_VOID_T<
        decltype(std::declval<T>().begin()),
        decltype(std::declval<T>().end())
    >> : std::true_type
    {};

    // has_push_back
    //   trait: detects T::push_back(value_type).
    template<typename T,
             typename = void>
    struct has_push_back : std::false_type
    {};

    template<typename T>
    struct has_push_back<T, D_VOID_T<decltype(
        std::declval<T>().push_back(
            std::declval<typename T::value_type>()))
    >> : std::true_type
    {};

    // has_insert
    //   trait: detects T::insert(value_type).
    template<typename T,
             typename = void>
    struct has_insert : std::false_type
    {};

    template<typename T>
    struct has_insert<T, D_VOID_T<decltype(
        std::declval<T>().insert(
            std::declval<typename T::value_type>()))
    >> : std::true_type
    {};

    // has_subscript_operator
    //   trait: detects T::operator[](size_t).
    template<typename T,
             typename = void>
    struct has_subscript_operator : std::false_type
    {};

    template<typename T>
    struct has_subscript_operator<T, D_VOID_T<
        decltype(std::declval<T>()[std::declval<std::size_t>()])
    >> : std::true_type
    {};

    // 3.2    Value type compatibility
    //--------------------------------------------------------------------------

    // value_types_compatible
    //   trait: true if both types expose value_type and those types are
    // convertible (From::value_type -> To::value_type).
    template<typename From,
             typename To,
             typename = void>
    struct value_types_compatible : std::false_type
    {};

    template<typename From,
             typename To>
    struct value_types_compatible<From, To, D_VOID_T<
        typename From::value_type,
        typename To::value_type
    >> : std::is_convertible<typename From::value_type,
                             typename To::value_type>
    {};

    // 3.3    Invocable mapping
    //--------------------------------------------------------------------------

    // is_invocable_mapping
    //   trait: true if Fn can be called with From& and produces a
    // result convertible to To&.
    template<typename Fn,
             typename From,
             typename To,
             typename = void>
    struct is_invocable_mapping : std::false_type
    {};

    template<typename Fn,
             typename From,
             typename To>
    struct is_invocable_mapping<Fn, From, To, D_VOID_T<
        decltype(std::declval<Fn>()(std::declval<From&>()))
    >> : std::is_convertible<
        decltype(std::declval<Fn>()(std::declval<From&>())),
        To>
    {};

NS_END  // internal

// are_value_type_compatible
//   trait: public interface - true if From's value_type is convertible
// to To's value_type.
template<typename From,
         typename To>
struct are_value_type_compatible
    : internal::value_types_compatible<
        clean_t<From>, clean_t<To>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename From,
             typename To>
    constexpr bool are_value_type_compatible_v =
        are_value_type_compatible<From, To>::value;
#endif

// is_structurally_adaptable
//   trait: true if Adaptee has enough structural surface to be
// adapted into Target's interface. Requires at minimum that both
// types share an iterable interface or both are sized.
template<typename Adaptee,
         typename Target>
struct is_structurally_adaptable
{
    static constexpr bool value =
        ( (internal::has_begin_end<Adaptee>::value &&
           internal::has_begin_end<Target>::value)    ||
          (internal::has_size_method<Adaptee>::value &&
           internal::has_size_method<Target>::value)  ||
          (internal::has_subscript_operator<Adaptee>::value &&
           internal::has_subscript_operator<Target>::value) );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Adaptee,
             typename Target>
    constexpr bool is_structurally_adaptable_v =
        is_structurally_adaptable<Adaptee, Target>::value;
#endif

// is_invocable_adapter
//   trait: true if Fn maps From to something convertible to To.
template<typename Fn,
         typename From,
         typename To>
struct is_invocable_adapter
    : internal::is_invocable_mapping<Fn, From, To>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Fn,
             typename From,
             typename To>
    constexpr bool is_invocable_adapter_v =
        is_invocable_adapter<Fn, From, To>::value;
#endif

// DAdaptationClass
//   struct: aggregate classification of an adaptee->target relationship.
template<typename Adaptee,
         typename Target>
struct DAdaptationClass
{
    static constexpr bool compatible_values =
        are_value_type_compatible<Adaptee, Target>::value;

    static constexpr bool structurally_adaptable =
        is_structurally_adaptable<Adaptee, Target>::value;

    static constexpr bool adaptee_iterable =
        internal::has_begin_end<Adaptee>::value;

    static constexpr bool target_iterable =
        internal::has_begin_end<Target>::value;

    static constexpr bool adaptee_sized =
        internal::has_size_method<Adaptee>::value;

    static constexpr bool target_sized =
        internal::has_size_method<Target>::value;

    static constexpr bool adaptee_indexable =
        internal::has_subscript_operator<Adaptee>::value;

    static constexpr bool target_indexable =
        internal::has_subscript_operator<Target>::value;

    static constexpr bool adaptee_has_push_back =
        internal::has_push_back<Adaptee>::value;

    static constexpr bool adaptee_has_insert =
        internal::has_insert<Adaptee>::value;

    // true if direct (no transform) adaptation is plausible
    static constexpr bool is_directly_adaptable =
        ( compatible_values &&
          structurally_adaptable );
};

// old name, until 0.9.0-rc.1
template<typename Adaptee,
         typename Target>
using adaptation_class = DAdaptationClass<Adaptee, Target>;


//==============================================================================
// 4.  OBJECT ADAPTER (C++11+)
//==============================================================================

// 4.1    DObjectAdapter
//------------------------------------------------------------------------------
// DObjectAdapter
//   class: composition-based adapter. Holds an adaptee via the
// specified OwnershipPolicy and delegates target interface calls
// to the adaptee through an AdaptationPolicy.
//
// AdaptationPolicy must provide static methods that map target
// operations onto adaptee operations:
//   static auto size(adaptee&) -> size_type;
//   static auto get(adaptee&, index) -> reference;
//   etc.
//
// Usage:
//   struct my_policy
//   {
//       static std::size_t size(const legacy_container& c)
//           { return c.num_elements(); }
//       static int& get(legacy_container& c, std::size_t i)
//           { return c.element_at(i); }
//   };
//
//   object_adapter<legacy_container, my_policy> adapted(legacy);
//   adapted.size();      // calls legacy.num_elements()
//   adapted.get(0);      // calls legacy.element_at(0)
template<typename Adaptee,
         typename AdaptationPolicy,
         typename OwnershipPolicy = DByReference>
class DObjectAdapter
{
private:
    using storage_policy = typename OwnershipPolicy::template
                               storage<Adaptee>;
    using stored_type    = typename storage_policy::stored_type;

public:
    using adaptee_type      = Adaptee;
    using adaptation_policy = AdaptationPolicy;
    using ownership_policy  = OwnershipPolicy;

    // DObjectAdapter
    /**
     * @brief Constructs an adapter over an adaptee, stored as the ownership
     *        policy says.
     *
     * @param[in] _adaptee  the adaptee, in its stored form.
     */
    explicit DObjectAdapter(
        stored_type _adaptee
    )
        : m_adaptee(std::forward<stored_type>(_adaptee))
    {}

    // adaptee
    /**
     * @brief Direct access to the underlying adaptee.
     *
     * @return a reference to it.
     */
    D_CONSTEXPR_CPP14 Adaptee&
    adaptee() noexcept
    {
        return storage_policy::access(m_adaptee);
    }

    // adaptee (const)
    /**
     * @brief Direct access to the underlying adaptee.
     *
     * @return a const reference to it.
     */
    D_CONSTEXPR_INLINE const Adaptee&
    adaptee() const noexcept
    {
        return storage_policy::access(m_adaptee);
    }

    // size
    /**
     * @brief The adaptee's size, through the adaptation policy.
     *
     * @return what the policy's size() returns.
     */
    template<typename P = AdaptationPolicy>
    auto size() const
        -> decltype(P::size(std::declval<const Adaptee&>()))
    {
        return AdaptationPolicy::size(adaptee());
    }

    // get
    /**
     * @brief An element of the adaptee, through the adaptation policy.
     *
     * @param[in] _i  the index.
     * @return what the policy's get() returns.
     */
    template<typename P = AdaptationPolicy,
             typename Index>
    auto get(
        Index _i
    )
        -> decltype(P::get(std::declval<Adaptee&>(), _i))
    {
        return AdaptationPolicy::get(adaptee(),
                                     _i);
    }

    // get (const)
    /**
     * @brief An element of the adaptee, through the adaptation policy.
     *
     * @param[in] _i  the index.
     * @return what the policy's get() returns.
     */
    template<typename P = AdaptationPolicy,
             typename Index>
    auto get(
        Index _i
    ) const
        -> decltype(P::get(std::declval<const Adaptee&>(), _i))
    {
        return AdaptationPolicy::get(adaptee(),
                                     _i);
    }

    // forward
    /**
     * @brief Forwards a call to the adaptee, through the adaptation policy.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return what the policy's forward() returns.
     */
    template<typename P = AdaptationPolicy,
             typename... Args>
    auto forward(
        Args&&... _args
    )
        -> decltype(P::forward(
            std::declval<Adaptee&>(),
            std::forward<Args>(_args)...))
    {
        return AdaptationPolicy::forward(
            adaptee(),
            std::forward<Args>(_args)...);
    }

private:
    stored_type m_adaptee;
};

// old name, until 0.9.0-rc.1
template<typename Adaptee,
         typename AdaptationPolicy,
         typename OwnershipPolicy = DByReference>
using object_adapter = DObjectAdapter<Adaptee,
                                      AdaptationPolicy,
                                      OwnershipPolicy>;


//==============================================================================
// 5.  CLASS ADAPTER (C++11+)
//==============================================================================

// 5.1    DClassAdapter
//------------------------------------------------------------------------------
// DClassAdapter
//   class: multiple-inheritance-based adapter. Inherits publicly from
// Target (to satisfy the target interface) and privately from Adaptee
// (to gain access to the adaptee's implementation). Derived must
// override target virtual methods and delegate to Adaptee members.
//
// Usage:
//   class my_adapter
//       : public class_adapter<target_interface, legacy_impl, my_adapter>
//   {
//   public:
//       void target_method() override
//       {
//           this->adaptee_ref().legacy_method();
//       }
//   };
template<typename Target,
         typename Adaptee,
         typename Derived>
class DClassAdapter : public  Target,
                      private Adaptee
{
protected:
    // adaptee_ref
    /**
     * @brief Gives derived classes access to the private base.
     *
     * @return a reference to the adaptee base.
     */
    Adaptee& adaptee_ref() noexcept
    {
        return static_cast<Adaptee&>(*this);
    }

    // adaptee_ref (const)
    /**
     * @brief Gives derived classes access to the private base.
     *
     * @return a const reference to the adaptee base.
     */
    const Adaptee& adaptee_ref() const noexcept
    {
        return static_cast<const Adaptee&>(*this);
    }

public:
    using target_type  = Target;
    using adaptee_type = Adaptee;

    DClassAdapter() = default;

    // DClassAdapter (copy)
    /**
     * @brief Constructs the adapter from a copy of an adaptee.
     *
     * @param[in] _a  the adaptee.
     */
    explicit DClassAdapter(
        const Adaptee& _a
    )
        : Target(),
          Adaptee(_a)
    {}

    // DClassAdapter (move)
    /**
     * @brief Constructs the adapter by moving an adaptee in.
     *
     * @param[in] _a  the adaptee, moved from.
     */
    explicit DClassAdapter(
        Adaptee&& _a
    )
        : Target(),
          Adaptee(std::move(_a))
    {}
};

// old name, until 0.9.0-rc.1
template<typename Target,
         typename Adaptee,
         typename Derived>
using class_adapter = DClassAdapter<Target, Adaptee, Derived>;


//==============================================================================
// 6.  INTERFACE ADAPTER - CRTP (C++11+)
//==============================================================================

// 6.1    DInterfaceAdapter
//------------------------------------------------------------------------------
// DInterfaceAdapter
//   class: CRTP base for zero-overhead interface adaptation. Derived
// implements the target interface by delegating to an internally held
// adaptee. Unlike object_adapter, there is no policy indirection - the
// mapping is hard-coded in Derived, yielding fully inlinable dispatch.
//
// Usage:
//   class stack_as_deque
//       : public interface_adapter<stack_as_deque, std::stack<int>>
//   {
//   public:
//       using interface_adapter::interface_adapter;
//
//       void push_back(int v)  { adaptee().push(v); }
//       void pop_back()        { adaptee().pop(); }
//       int& back()            { return adaptee().top(); }
//       std::size_t size()     { return adaptee().size(); }
//   };
template<typename Derived,
         typename Adaptee,
         typename OwnershipPolicy = DByValue>
class DInterfaceAdapter
{
private:
    using storage_policy = typename OwnershipPolicy::template
                               storage<Adaptee>;
    using stored_type    = typename storage_policy::stored_type;

public:
    using adaptee_type     = Adaptee;
    using ownership_policy = OwnershipPolicy;

    DInterfaceAdapter() = default;

    // DInterfaceAdapter
    /**
     * @brief Constructs an adapter over an adaptee, stored as the ownership
     *        policy says.
     *
     * @param[in] _adaptee  the adaptee, in its stored form.
     */
    explicit DInterfaceAdapter(
        stored_type _adaptee
    )
        : m_adaptee(std::forward<stored_type>(_adaptee))
    {}

protected:
    // adaptee
    /**
     * @brief The underlying adaptee.
     *
     * @return a reference to it.
     */
    D_CONSTEXPR_CPP14 Adaptee&
    adaptee() noexcept
    {
        return storage_policy::access(m_adaptee);
    }

    // adaptee (const)
    /**
     * @brief The underlying adaptee.
     *
     * @return a const reference to it.
     */
    D_CONSTEXPR_INLINE const Adaptee&
    adaptee() const noexcept
    {
        return storage_policy::access(m_adaptee);
    }

private:
    stored_type m_adaptee;
};

// old name, until 0.9.0-rc.1
template<typename Derived,
         typename Adaptee,
         typename OwnershipPolicy = DByValue>
using interface_adapter = DInterfaceAdapter<Derived, Adaptee, OwnershipPolicy>;


//==============================================================================
// 7.  METHOD FORWARDING POLICIES
//==============================================================================

// These are mix-in policies for object_adapter. Each defines how
// individual method calls are mapped from the target to the adaptee.

// 7.1    DForwardAsIs
//------------------------------------------------------------------------------
// DForwardAsIs
//   policy: forwards calls to identically-named methods on the
// adaptee. The simplest mapping - target.foo(args) -> adaptee.foo(args).
struct DForwardAsIs
{
    // invoke
    /**
     * @brief Calls the adaptee's member with the arguments as they are.
     *
     * @param[in,out] _a     the adaptee.
     * @param[in]     _m     the adaptee's member function to call.
     * @param[in]     _args  the arguments, forwarded.
     * @return the member's result.
     */
    template<typename Adaptee,
             typename Method,
             typename... Args>
    static
    auto invoke(
        Adaptee&  _a,
        Method    _m,
        Args&&... _args
    ) -> decltype((_a.*_m)(std::forward<Args>(_args)...))
    {
        return (_a.*_m)(std::forward<Args>(_args)...);
    }
};

// old name, until 0.9.0-rc.1
using forward_as_is = DForwardAsIs;

// 7.2    DForwardWithTransform
//------------------------------------------------------------------------------
// DForwardWithTransform
//   policy: applies a transformation function to each argument before
// forwarding. Useful for unit conversion, type coercion, etc.
template<typename Transform>
struct DForwardWithTransform
{
    // invoke
    /**
     * @brief Calls the adaptee's member with each argument transformed.
     *
     * @param[in,out] _a      the adaptee.
     * @param[in]     _m      the adaptee's member function to call.
     * @param[in,out] _xform  applied to each argument.
     * @param[in]     _args   the arguments, forwarded.
     * @return the member's result.
     */
    template<typename Adaptee,
             typename Method,
             typename... Args>
    static
    auto invoke(
        Adaptee&   _a,
        Method     _m,
        Transform& _xform,
        Args&&...  _args
    ) -> decltype((_a.*_m)(_xform(std::forward<Args>(_args))...))
    {
        return (_a.*_m)(_xform(std::forward<Args>(_args))...);
    }
};

// old name, until 0.9.0-rc.1
template<typename Transform>
using forward_with_transform = DForwardWithTransform<Transform>;


//==============================================================================
// 8.  FUNCTION ADAPTERS (C++11+)
//==============================================================================

// 8.1    DFunctionAdapter
//------------------------------------------------------------------------------
// DFunctionAdapter
//   class: wraps a callable and adapts its signature. Stores an inner
// callable and an optional pre-processing transform applied to
// arguments before forwarding.
//
// Usage:
//   auto adapted = function_adapter<decltype(fn), decltype(xform)>(fn, xform);
//   adapted(args...);  // calls xform on each arg, then fn
template<typename Fn,
         typename Transform = void>
class DFunctionAdapter
{
public:
    using function_type  = Fn;
    using transform_type = Transform;

    // DFunctionAdapter
    /**
     * @brief Constructs the adapter of a callable and an argument transform.
     *
     * @param[in] _fn     the callable.
     * @param[in] _xform  applied to each argument.
     */
    DFunctionAdapter(
        Fn        _fn,
        Transform _xform
    )
        : m_fn(std::move(_fn)),
          m_xform(std::move(_xform))
    {}

    // operator()
    /**
     * @brief Calls the callable with each argument transformed.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    )
        -> decltype(std::declval<Fn>()(
            std::declval<Transform>()(std::forward<Args>(_args))...))
    {
        return m_fn(m_xform(std::forward<Args>(_args))...);
    }

    // operator() (const)
    /**
     * @brief Calls the callable with each argument transformed.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) const
        -> decltype(std::declval<const Fn>()(
            std::declval<const Transform>()(std::forward<Args>(_args))...))
    {
        return m_fn(m_xform(std::forward<Args>(_args))...);
    }

private:
    Fn         m_fn;
    Transform m_xform;
};

// old name, until 0.9.0-rc.1
template<typename Fn,
         typename Transform = void>
using function_adapter = DFunctionAdapter<Fn, Transform>;

// function_adapter (no transform specialization)
//   class: passthrough adapter that simply wraps a callable with no
// argument transformation. Useful as a uniform wrapper type.
template<typename Fn>
class DFunctionAdapter<Fn, void>
{
public:
    using function_type = Fn;

    // DFunctionAdapter (no transform)
    /**
     * @brief Constructs the adapter of a callable.
     *
     * @param[in] _fn  the callable.
     */
    explicit DFunctionAdapter(
        Fn _fn
    )
        : m_fn(std::move(_fn))
    {}

    // operator()
    /**
     * @brief Calls the callable with the arguments.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) -> decltype(std::declval<Fn>()(std::forward<Args>(_args)...))
    {
        return m_fn(std::forward<Args>(_args)...);
    }

    // operator() (const)
    /**
     * @brief Calls the callable with the arguments.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) const -> decltype(std::declval<const Fn>()(std::forward<Args>(_args)...))
    {
        return m_fn(std::forward<Args>(_args)...);
    }

private:
    Fn m_fn;
};

// 8.2    DResultAdapter
//------------------------------------------------------------------------------
// DResultAdapter
//   class: wraps a callable and transforms its return value through
// a post-processing function.
//
// Usage:
//   result_adapter ra(strlen, [](std::size_t n){ return (int)n; });
//   int len = ra("hello");
template<typename Fn,
         typename ResultTransform>
class DResultAdapter
{
public:
    using function_type  = Fn;
    using transform_type = ResultTransform;

    // DResultAdapter
    /**
     * @brief Constructs the adapter of a callable and a result transform.
     *
     * @param[in] _fn     the callable.
     * @param[in] _xform  applied to the callable's result.
     */
    DResultAdapter(
        Fn              _fn,
        ResultTransform _xform
    )
        : m_fn(std::move(_fn)),
          m_xform(std::move(_xform))
    {}

    // operator()
    /**
     * @brief Calls the callable, then transforms its result.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the transformed result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) -> decltype(std::declval<ResultTransform>()(
           std::declval<Fn>()(std::forward<Args>(_args)...)))
    {
        return m_xform(m_fn(std::forward<Args>(_args)...));
    }

    // operator() (const)
    /**
     * @brief Calls the callable, then transforms its result.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the transformed result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) const -> decltype(std::declval<const ResultTransform>()(
                 std::declval<const Fn>()(std::forward<Args>(_args)...)))
    {
        return m_xform(m_fn(std::forward<Args>(_args)...));
    }

private:
    Fn               m_fn;
    ResultTransform m_xform;
};

// old name, until 0.9.0-rc.1
template<typename Fn,
         typename ResultTransform>
using result_adapter = DResultAdapter<Fn, ResultTransform>;

// 8.3    DArgumentAdapter
//------------------------------------------------------------------------------
// DArgumentAdapter
//   class: wraps a callable and individually transforms each argument
// position through a tuple of per-position transforms.
//
// Usage:
//   argument_adapter aa(fn, std::make_tuple(to_int, to_float));
//   aa("42", "3.14");  // calls fn(to_int("42"), to_float("3.14"))
template<typename Fn,
         typename ArgTransformTuple>
class DArgumentAdapter
{
public:
    // DArgumentAdapter
    /**
     * @brief Constructs the adapter of a callable and one transform for each
     *        argument.
     *
     * @param[in] _fn      the callable.
     * @param[in] _xforms  the transforms, one for each argument.
     */
    DArgumentAdapter(
        Fn                _fn,
        ArgTransformTuple _xforms
    )
        : m_fn(std::move(_fn)),
          m_xforms(std::move(_xforms))
    {}

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

    // operator()
    /**
     * @brief Calls the callable with each argument transformed by its own
     *        transform.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    )
    {
        return m_invoke_impl(re_std::index_sequence_for<Args...>{},
                             std::forward<Args>(_args)...);
    }

private:
    // invoke_impl
    /**
     * @brief operator()'s expansion over the argument indices.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the callable's result.
     */
    template<std::size_t... Is,
             typename...    Args>
    auto m_invoke_impl(
        re_std::index_sequence<Is...>,
        Args&&... _args
    )
    {
        return m_fn(
            std::get<Is>(m_xforms)(std::forward<Args>(_args))...);
    }

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

private:
    Fn                 m_fn;
    ArgTransformTuple m_xforms;
};

// old name, until 0.9.0-rc.1
template<typename Fn,
         typename ArgTransformTuple>
using argument_adapter = DArgumentAdapter<Fn, ArgTransformTuple>;

// 8.4    DComposeAdapter
//------------------------------------------------------------------------------
// DComposeAdapter
//   class: function composition adapter. Chains two callables such
// that operator()(args...) evaluates Outer(Inner(args...)).
template<typename Outer,
         typename Inner>
class DComposeAdapter
{
public:
    // DComposeAdapter
    /**
     * @brief Constructs the composition of two callables.
     *
     * @param[in] _outer  the callable applied second.
     * @param[in] _inner  the callable applied first.
     */
    DComposeAdapter(
        Outer _outer,
        Inner _inner
    )
        : m_outer(std::move(_outer)),
          m_inner(std::move(_inner))
    {}

    // operator()
    /**
     * @brief Calls the inner callable, then the outer on its result.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the outer callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) -> decltype(std::declval<Outer>()(
           std::declval<Inner>()(std::forward<Args>(_args)...)))
    {
        return m_outer(m_inner(std::forward<Args>(_args)...));
    }

    // operator() (const)
    /**
     * @brief Calls the inner callable, then the outer on its result.
     *
     * @param[in] _args  the arguments, forwarded.
     * @return the outer callable's result.
     */
    template<typename... Args>
    auto operator()(
        Args&&... _args
    ) const -> decltype(std::declval<const Outer>()(
                 std::declval<const Inner>()(std::forward<Args>(_args)...)))
    {
        return m_outer(m_inner(std::forward<Args>(_args)...));
    }

private:
    Outer m_outer;
    Inner m_inner;
};

// old name, until 0.9.0-rc.1
template<typename Outer,
         typename Inner>
using compose_adapter = DComposeAdapter<Outer, Inner>;


//==============================================================================
// 9.  VIEW ADAPTERS (C++11+)
//==============================================================================

// 9.1    DAdaptedRef
//------------------------------------------------------------------------------
// DAdaptedRef
//   class: non-owning mutable reference adapter. Holds a reference to
// an adaptee and exposes the target interface by delegating through
// an AdaptationPolicy - identical to object_adapter<by_reference>
// but with a lighter, view-semantic API.
template<typename Adaptee,
         typename AdaptationPolicy>
class DAdaptedRef
{
public:
    using adaptee_type      = Adaptee;
    using adaptation_policy = AdaptationPolicy;

    // DAdaptedRef
    /**
     * @brief Constructs a view over an adaptee, by reference.
     *
     * @param[in,out] _adaptee  the adaptee; it must outlive the view.
     */
    explicit DAdaptedRef(
        Adaptee& _adaptee
    ) noexcept
        : m_ref(_adaptee)
    {}

    // adaptee
    /**
     * @brief The adaptee.
     *
     * @return a reference to it.
     */
    Adaptee& adaptee() noexcept
    {
        return m_ref;
    }

    // adaptee (const)
    /**
     * @brief The adaptee.
     *
     * @return a const reference to it.
     */
    const Adaptee& adaptee() const noexcept
    {
        return m_ref;
    }

    // size
    /**
     * @brief The adaptee's size, through the adaptation policy.
     *
     * @return what the policy's size() returns.
     */
    template<typename P = AdaptationPolicy>
    auto size() const
        -> decltype(P::size(std::declval<const Adaptee&>()))
    {
        return AdaptationPolicy::size(m_ref);
    }

    // get
    /**
     * @brief An element of the adaptee, through the adaptation policy.
     *
     * @param[in] _i  the index.
     * @return what the policy's get() returns.
     */
    template<typename P = AdaptationPolicy,
             typename Index>
    auto get(
        Index _i
    )
        -> decltype(P::get(std::declval<Adaptee&>(), _i))
    {
        return AdaptationPolicy::get(m_ref,
                                     _i);
    }

    // get (const)
    /**
     * @brief An element of the adaptee, through the adaptation policy.
     *
     * @param[in] _i  the index.
     * @return what the policy's get() returns.
     */
    template<typename P = AdaptationPolicy,
             typename Index>
    auto get(
        Index _i
    ) const
        -> decltype(P::get(std::declval<const Adaptee&>(), _i))
    {
        return AdaptationPolicy::get(m_ref,
                                     _i);
    }

private:
    Adaptee& m_ref;
};

// old name, until 0.9.0-rc.1
template<typename Adaptee,
         typename AdaptationPolicy>
using adapted_ref = DAdaptedRef<Adaptee, AdaptationPolicy>;

// 9.2    DAdaptedConstRef
//------------------------------------------------------------------------------
// DAdaptedConstRef
//   class: non-owning const reference adapter. Read-only view of an
// adaptee through a target interface policy.
template<typename Adaptee,
         typename AdaptationPolicy>
class DAdaptedConstRef
{
public:
    using adaptee_type      = Adaptee;
    using adaptation_policy = AdaptationPolicy;

    // DAdaptedConstRef
    /**
     * @brief Constructs a read-only view over an adaptee, by reference.
     *
     * @param[in] _adaptee  the adaptee; it must outlive the view.
     */
    explicit DAdaptedConstRef(
        const Adaptee& _adaptee
    ) noexcept
        : m_ref(_adaptee)
    {}

    // adaptee
    /**
     * @brief The adaptee.
     *
     * @return a const reference to it.
     */
    const Adaptee& adaptee() const noexcept
    {
        return m_ref;
    }

    // size
    /**
     * @brief The adaptee's size, through the adaptation policy.
     *
     * @return what the policy's size() returns.
     */
    template<typename P = AdaptationPolicy>
    auto size() const
        -> decltype(P::size(std::declval<const Adaptee&>()))
    {
        return AdaptationPolicy::size(m_ref);
    }

    // get
    /**
     * @brief An element of the adaptee, through the adaptation policy.
     *
     * @param[in] _i  the index.
     * @return what the policy's get() returns.
     */
    template<typename P = AdaptationPolicy,
             typename Index>
    auto get(
        Index _i
    ) const
        -> decltype(P::get(std::declval<const Adaptee&>(), _i))
    {
        return AdaptationPolicy::get(m_ref,
                                     _i);
    }

private:
    const Adaptee& m_ref;
};

// old name, until 0.9.0-rc.1
template<typename Adaptee,
         typename AdaptationPolicy>
using adapted_const_ref = DAdaptedConstRef<Adaptee, AdaptationPolicy>;

// 9.3    DAdaptedView
//------------------------------------------------------------------------------
// DAdaptedView
//   class: non-owning adapter that presents an adaptee's iteration
// interface through a projection function. Each dereferenced element
// is transformed by Projection before being returned.
//
// Usage:
//   std::vector<std::pair<int,std::string>> data = ...;
//   auto keys = adapted_view(data, [](auto& p){ return p.first; });
//   for (auto k : keys) { ... }
template<typename Adaptee,
         typename Projection>
class DAdaptedView
{
public:
    using adaptee_type   = Adaptee;
    using projection_type = Projection;

    // DAdaptedView
    /**
     * @brief Constructs a view over an adaptee that projects each element.
     *
     * @param[in,out] _adaptee  the adaptee; it must outlive the view.
     * @param[in]     _proj     the projection.
     */
    DAdaptedView(
        Adaptee&   _adaptee,
        Projection _proj
    )
        : m_ref(_adaptee),
          m_proj(std::move(_proj))
    {}

    // projected_iterator
    //   class: iterator that applies the projection on dereference.
    class iterator
    {
    private:
        using inner_iterator = decltype(std::begin(
            std::declval<Adaptee&>()));

    public:
        // iterator
        /**
         * @brief Constructs an iterator over the adaptee that projects what it
         *        points at.
         *
         * @param[in] _it    the underlying iterator.
         * @param[in] _proj  the projection; it must outlive the iterator.
         */
        explicit iterator(
            inner_iterator _it,
            Projection*    _proj
        )
            : m_it(_it),
              m_proj(_proj)
        {}

        // operator*
        /**
         * @brief The projected element.
         *
         * @return the projection's result.
         */
        auto operator*()
            -> decltype(std::declval<Projection>()(
                   *std::declval<inner_iterator>()))
        {
            return (*m_proj)(*m_it);
        }

        // operator++ (prefix)
        /**
         * @brief Steps to the next element.
         *
         * @return `*this`.
         */
        iterator& operator++()
        {
            ++m_it;

            return *this;
        }

        // operator++ (postfix)
        /**
         * @brief Steps to the next element.
         *
         * @return the iterator as it was before the step.
         */
        iterator operator++(
            int
        )
        {
            iterator tmp = *this;
            ++m_it;

            return tmp;
        }

        // operator==
        /**
         * @brief Whether two iterators are at the same element.
         *
         * @param[in] _lhs  one iterator.
         * @param[in] _rhs  the other.
         * @return `true` if they are.
         */
        friend
        bool operator==(
            const iterator& _lhs,
            const iterator& _rhs
        )
        {
            return (_lhs.m_it == _rhs.m_it);
        }

        // operator!=
        /**
         * @brief Whether two iterators are at different elements.
         *
         * @param[in] _lhs  one iterator.
         * @param[in] _rhs  the other.
         * @return `true` if they are.
         */
        friend
        bool operator!=(
            const iterator& _lhs,
            const iterator& _rhs
        )
        {
            return !(_lhs == _rhs);
        }

    private:
        inner_iterator m_it;
        Projection*   m_proj;
    };

    // begin
    /**
     * @brief An iterator at the first element.
     *
     * @return the iterator.
     */
    iterator begin()
    {
        return iterator(std::begin(m_ref),
                        &m_proj);
    }

    // end
    /**
     * @brief An iterator past the last element.
     *
     * @return the iterator.
     */
    iterator end()
    {
        return iterator(std::end(m_ref),
                        &m_proj);
    }

    // size
    /**
     * @brief The adaptee's size.
     *
     * @return what the adaptee's size() returns.
     */
    auto size() const -> decltype(std::declval<const Adaptee&>().size())
    {
        return m_ref.size();
    }

private:
    Adaptee&   m_ref;
    Projection m_proj;
};

// old name, until 0.9.0-rc.1
template<typename Adaptee,
         typename Projection>
using adapted_view = DAdaptedView<Adaptee, Projection>;


//==============================================================================
// 10.  CONVENIENCE FACTORIES (C++14+)
//==============================================================================

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// 10.1   make_object_adapter
//------------------------------------------------------------------------------
// make_object_adapter
/**
 * @brief Deduces template arguments for object_adapter.
 *
 * @param[in,out] _adaptee  the adaptee.
 * @return the adapter, by reference.
 */
template<typename AdaptationPolicy,
         typename Adaptee>
inline
auto
make_object_adapter(
    Adaptee& _adaptee
)
{
    return DObjectAdapter<Adaptee,
                          AdaptationPolicy,
                          DByReference>(_adaptee);
}

// make_owning_adapter
/**
 * @brief Creates a by-value owning object_adapter.
 *
 * @param[in] _adaptee  the adaptee, moved in.
 * @return the adapter.
 */
template<typename AdaptationPolicy,
         typename Adaptee>
inline
auto
make_owning_adapter(
    Adaptee _adaptee
)
{
    return DObjectAdapter<Adaptee,
                          AdaptationPolicy,
                          DByValue>(std::move(_adaptee));
}

// 10.2   make_function_adapter
//------------------------------------------------------------------------------
// make_function_adapter
/**
 * @brief Deduces template arguments for function_adapter.
 *
 * @param[in] _fn     the callable.
 * @param[in] _xform  applied to each argument.
 * @return the adapter.
 */
template<typename Fn,
         typename Transform>
inline
auto
make_function_adapter(
    Fn&&        _fn,
    Transform&& _xform
)
{
    return DFunctionAdapter<typename std::decay<Fn>::type,
                            typename std::decay<Transform>::type>(
        std::forward<Fn>(_fn),
        std::forward<Transform>(_xform));
}

// make_function_adapter (no transform)
/**
 * @brief Deduces template arguments for function_adapter, with no transform.
 *
 * @param[in] _fn  the callable.
 * @return the adapter.
 */
template<typename Fn>
inline
auto
make_function_adapter(
    Fn&& _fn
)
{
    return DFunctionAdapter<typename std::decay<Fn>::type>(
        std::forward<Fn>(_fn));
}

// make_result_adapter
/**
 * @brief Deduces template arguments for result_adapter.
 *
 * @param[in] _fn     the callable.
 * @param[in] _xform  applied to the callable's result.
 * @return the adapter.
 */
template<typename Fn,
         typename ResultTransform>
inline
auto
make_result_adapter(
    Fn&&              _fn,
    ResultTransform&& _xform
)
{
    return DResultAdapter<typename std::decay<Fn>::type,
                          typename std::decay<ResultTransform>::type>(
        std::forward<Fn>(_fn),
        std::forward<ResultTransform>(_xform));
}

// make_compose
/**
 * @brief Creates a compose_adapter from two callables.
 *
 * @param[in] _outer  the callable applied second.
 * @param[in] _inner  the callable applied first.
 * @return the composition.
 */
template<typename Outer,
         typename Inner>
inline
auto
make_compose(
    Outer&& _outer,
    Inner&& _inner
)
{
    return DComposeAdapter<typename std::decay<Outer>::type,
                           typename std::decay<Inner>::type>(
        std::forward<Outer>(_outer),
        std::forward<Inner>(_inner));
}

// 10.3   make_adapted_ref
//------------------------------------------------------------------------------
// make_adapted_ref
/**
 * @brief Deduces template arguments for adapted_ref.
 *
 * @param[in,out] _adaptee  the adaptee.
 * @return the view.
 */
template<typename AdaptationPolicy,
         typename Adaptee>
inline
auto
make_adapted_ref(
    Adaptee& _adaptee
)
{
    return DAdaptedRef<Adaptee, AdaptationPolicy>(_adaptee);
}

// make_adapted_view
/**
 * @brief Deduces template arguments for adapted_view.
 *
 * @param[in,out] _adaptee  the adaptee.
 * @param[in]     _proj     the projection.
 * @return the view.
 */
template<typename Adaptee,
         typename Projection>
inline
auto
make_adapted_view(
    Adaptee&     _adaptee,
    Projection&& _proj
)
{
    return DAdaptedView<Adaptee, typename std::decay<Projection>::type>(
        _adaptee,
        std::forward<Projection>(_proj));
}

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER


//==============================================================================
// 11.  CONCEPT-CONSTRAINED ADAPTERS (C++20+)
//==============================================================================

#if D_ADAPTER_HAS_CONCEPTS

// 11.1   adaptable_to (concept)
//------------------------------------------------------------------------------
// adaptable_to
//   concept: constrains types that share enough structural surface for
// direct adaptation (compatible value types + structural overlap).
template<typename Adaptee,
         typename Target>
concept adaptable_to =
    ( are_value_type_compatible<Adaptee, Target>::value &&
      is_structurally_adaptable<Adaptee, Target>::value );

// 11.2   adapter_for (concept)
//------------------------------------------------------------------------------
// adapter_for
//   concept: constrains an adapter type that exposes both adaptee()
// and at least one target-interface method (size or get).
template<typename Adapter>
concept adapter_for = requires(Adapter& _a, const Adapter& _ca)
{
    _a.adaptee();
    { _ca.size() } -> std::convertible_to<std::size_t>;
};

// 11.3   function_adaptable (concept)
//------------------------------------------------------------------------------
// function_adaptable
//   concept: constrains callables that can be wrapped by
// function_adapter (must be invocable).
template<typename Fn,
         typename... Args>
concept function_adaptable = std::invocable<Fn, Args...>;

// constrained_adapt
/**
 * @brief Concept-constrained factory for object adapters.
 *
 * @param[in,out] _adaptee  the adaptee.
 * @return the adapter, by reference.
 */
template<typename AdaptationPolicy,
         typename Adaptee,
         typename Target>
    requires adaptable_to<Adaptee, Target>
inline auto
constrained_adapt(
    Adaptee& _adaptee
)
{
    return DObjectAdapter<Adaptee,
                          AdaptationPolicy,
                          DByReference>(_adaptee);
}

#endif  // D_ADAPTER_HAS_CONCEPTS

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_PARADIGM_ADAPTER_HPP
