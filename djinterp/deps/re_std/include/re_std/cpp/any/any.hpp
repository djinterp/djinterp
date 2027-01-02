/*******************************************************************************
* re_std [any]                                                           any.hpp
*
* any class header:
*   Constexpr-friendly type-erased value container. A portable alternative
* to std::any with compile-time evaluation support for small trivial types.
*
*   TWO STORAGE PATHS:
*
*   1. SBO (small buffer optimization) - constexpr-capable.
*      A union of fundamental categories stores any type whose value can
*      be losslessly represented as one of:
*        - bool
*        - signed integral     (char through long long)
*        - unsigned integral   (unsigned char through unsigned long long)
*        - floating point      (float, double)
*        - enum                (stored as underlying integral type)
*        - pointer             (T* stored as void*)
*        - const pointer       (const T* stored as const void*)
*      Construction and typed retrieval via get<T>() are constexpr
*      functions for these types from C++14. any is a literal type from
*      C++20, whose constexpr destructor it needs: only then can an any
*      be a constexpr variable or a local of a constant expression, and
*      copy, move, swap and reset are constexpr too.
*   2. Heap - runtime only.
*      Types that do not fit the SBO (class types, containers, large
*      aggregates) are stored in a heap-allocated control block with
*      type-erased copy/move/destroy via function pointer ops table.
*      Requires RE_STD_HAS_HEADER_NEW. NOT constexpr.
*
*   TYPE IDENTITY:
*   Each stored type has a unique identity derived from the address of
* a static function template instantiation. RTTI-free type checking
* via holds<T>() with zero virtual dispatch overhead.
*
*   PORTABILITY:
*   - C++98/03: SBO with explicit per-type constructors, tag-dispatched
*     get<T>(), safe-bool idiom. No constexpr.
*   - C++11:    SBO via SFINAE-dispatched template constructors,
*     explicit operator bool, noexcept. Not constexpr.
*   - C++14+:   constexpr SBO construction and retrieval functions.
*   - C++20+:   a literal type: constexpr destructor, copy, move,
*     assignment, swap and reset, so an SBO any works at compile time.
*   - Function pointers are stored on the heap at every level.
*   - Enum SBO gated on RE_STD_HAS_IS_ENUM / RE_STD_HAS_UNDERLYING_TYPE.
*   - Move semantics gated on RE_STD_LANG_HAS_RVALUE_REFERENCES.
*   - Heap path gated on RE_STD_HAS_HEADER_NEW.
*   - Emplace gated on RE_STD_LANG_HAS_VARIADIC_TEMPLATES.
*
*   Uses:
*     config.hpp         - RE_STD_* configuration: language level, features,
*                          headers, RE_STD_CONSTEXPR and its levels
*     type_traits/       - re_std type traits (no <type_traits> dependency)
*
* HOW TO USE
* ----------
*   Include this header for re_std::any, re_std::any_type_id_of,
* re_std::any_type_id_of_v and re_std::DAnyCategory, part of re_std's <any>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/any/any.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.06
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  TYPE IDENTITY
    -------------
2.  STORAGE CATEGORY
    ----------------
3.  SBO STORAGE UNION
    -----------------
4.  HEAP CONTROL BLOCK
    ------------------
5.  ANY CLASS
    ---------
*/

#ifndef RE_STD_ANY_HPP
#define RE_STD_ANY_HPP 1

// `any` keeps a scalar in a `long long` or `unsigned long long` member, so it
// exists wherever `long long` does (decision 4.6): every C++11 build, and
// C++98 as the extension, where the diagnostic pair keeps -pedantic quiet.
// Under ISO strict C++98 there is no `long long`, and `any` is absent -
// re_std's rule is omit, don't degrade.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

// std
#include <cstddef>                       // size_t
// re_std

#if RE_STD_HAS_HEADER_NEW
    // std
    #include <new>  // placement new
#endif

#if RE_STD_HAS_HEADER_UTILITY
    // std
    #include <utility>  // swap
#endif

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
    // std
    #include <initializer_list>  // initializer_list
#endif

// re_std - re_std's own traits, never std's: the names below are declared
// in namespace re_std, so importing std's would collide with them the moment
// a translation unit also includes re_std's type_traits.
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/is_const.hpp"           // is_const
#include "../type_traits/is_enum.hpp"            // is_enum
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "../type_traits/is_function.hpp"        // is_function
#include "../type_traits/is_integral.hpp"        // is_integral
#include "../type_traits/is_lvalue_reference.hpp"  // is_lvalue_reference
#include "../type_traits/is_pointer.hpp"         // is_pointer
#include "../type_traits/is_same.hpp"            // is_same
#include "../type_traits/is_signed.hpp"          // is_signed
#include "../type_traits/is_unsigned.hpp"        // is_unsigned
#include "../type_traits/remove_pointer.hpp"     // remove_pointer
#include "../type_traits/underlying_type.hpp"    // underlying_type


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================
// null pointer constant for C++98/03 compatibility. On C++11+,
// resolves to nullptr. On C++98/03, resolves to 0.
// NOTE: should migrate to the core header in future.

namespace re_std
{


//==============================================================================
// 1.  TYPE IDENTITY
//==============================================================================
// A unique identity per type, derived from the address of a
// function template instantiation. No RTTI required. The address
// of each instantiation is a constant expression (C++11+),
// enabling constexpr type checking on those compilers.

// any_type_id
//   type: opaque identifier for a stored type.
typedef void(*any_type_id)();

namespace internal
{

    /**
     * @brief Does nothing and is never called: its address, one per Type, is
     *        Type's identity.
     */
    template<typename Type>
    void
    any_type_tag_fn()
    {
        return;
    }

}  // internal

// any_type_id_of
//   trait: yields the any_type_id for Type.
template<typename Type>
struct any_type_id_of
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    RE_STD_STATIC_CONSTEXPR any_type_id value = &internal::any_type_tag_fn<Type>;
#else
    static const any_type_id value;
#endif
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // out-of-class definition (ODR safety)
    template<typename Type>
    RE_STD_CONSTEXPR any_type_id any_type_id_of<Type>::value;
#else
    // C++98/03: function pointer address requires out-of-class
    // definition; not a constant expression.
    template<typename Type>
    const any_type_id any_type_id_of<Type>::value =
        &internal::any_type_tag_fn<Type>;
#endif

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
    // any_type_id_of_v
    //   variable: variable template: value of any_type_id_of<Type>.
    template<typename Type>
    RE_STD_CONSTEXPR any_type_id any_type_id_of_v = any_type_id_of<Type>::value;
#endif


//==============================================================================
// 2.  STORAGE CATEGORY
//==============================================================================

// DAnyCategory
//   enum: identifies which union member is active.
// note: struct-wrapped enum for C++98/03 compatibility. On
// C++11+, could be enum class; kept as struct for a single
// implementation path.
struct DAnyCategory
{
    // Value
    //   enum: the categories: which union member holds the value, or cat_heap
    // when it lives on the heap.
    enum Value
    {
        cat_empty    = 0,
        cat_bool     = 1,
        cat_signed   = 2,
        cat_unsigned = 3,
        cat_floating = 4,
        cat_pointer  = 5,
        cat_cpointer = 6,
        cat_heap     = 7
    };
};

namespace internal
{

    // any_category_of
    //   trait: maps a type to its SBO storage category.
    // Defaults to cat_heap for types not handled by the SBO.

    // ---- C++11+ path: SFINAE partial specializations -----------------

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // any_category_of
    //   trait: cat_heap, the fallback: a type the small buffer does not hold is
    // stored on the heap.
    template<typename Type,
             typename = void>
    struct any_category_of
    {
        static const int value = DAnyCategory::cat_heap;
    };

    // any_category_of<bool>
    //   trait: cat_bool: a bool is held inline.
    template<>
    struct any_category_of<bool>
    {
        static const int value = DAnyCategory::cat_bool;
    };

    // any_category_of<Type, enable_if<...>>
    //   trait: cat_signed: a signed integral type other than bool is held
    // inline.
    template<typename Type>
    struct any_category_of<Type,
        typename enable_if<
            ( is_integral<Type>::value  &&
              is_signed<Type>::value    &&
              !is_same<Type, bool>::value )
        >::type>
    {
        static const int value = DAnyCategory::cat_signed;
    };

    // any_category_of<Type, enable_if<...>>
    //   trait: cat_unsigned: an unsigned integral type other than bool is held
    // inline.
    template<typename Type>
    struct any_category_of<Type,
        typename enable_if<
            ( is_integral<Type>::value  &&
              is_unsigned<Type>::value  &&
              !is_same<Type, bool>::value )
        >::type>
    {
        static const int value = DAnyCategory::cat_unsigned;
    };

    // any_category_of<Type, enable_if<...>>
    //   trait: cat_floating: a floating-point type is held inline.
    template<typename Type>
    struct any_category_of<Type,
        typename enable_if<
            is_floating_point<Type>::value
        >::type>
    {
        static const int value = DAnyCategory::cat_floating;
    };

    // enum types (stored via underlying integral)
#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
    // any_category_of<Type, enable_if<...>>
    //   trait: cat_signed or cat_unsigned, as the enum's underlying type is: an
    // enum is held as its underlying integer.
    template<typename Type>
    struct any_category_of<Type,
        typename enable_if<
            is_enum<Type>::value
        >::type>
    {
        static const int value =
            ( is_signed<
                  typename underlying_type<Type>::type
              >::value
              ? DAnyCategory::cat_signed
              : DAnyCategory::cat_unsigned );
    };
#endif  // RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE

    // any_category_of<Type*, enable_if<...>>
    //   trait: cat_pointer: a pointer to a non-const object is held inline; a
    // function pointer goes to the heap.
    template<typename Type>
    struct any_category_of<Type*,
        typename enable_if<
            ( !is_function<Type>::value &&
              !is_const<Type>::value )
        >::type>
    {
        static const int value = DAnyCategory::cat_pointer;
    };

    // any_category_of<const Type*, enable_if<...>>
    //   trait: cat_cpointer: a pointer to a const object is held inline; a
    // function pointer goes to the heap.
    template<typename Type>
    struct any_category_of<const Type*,
        typename enable_if<
            !is_function<Type>::value
        >::type>
    {
        static const int value = DAnyCategory::cat_cpointer;
    };

    // ---- C++98/03 path: explicit specializations ---------------------

#else  // C++98/03

    // any_category_of
    //   trait: cat_heap, the fallback before C++11. Its second parameter, which
    // C++98 allows a class template to default, lets the enum and pointer
    // specializations below exclude by trait.
    template<typename Type,
             typename Enable = void>
    struct any_category_of
    {
        static const int value = DAnyCategory::cat_heap;
    };

    // any_category_of<bool>
    //   trait: cat_bool: a bool is held inline.
    template<>
    struct any_category_of<bool>
    {
        static const int value = DAnyCategory::cat_bool;
    };

    // any_category_of<signed char>
    //   trait: cat_signed: signed char is held inline.
    template<>
    struct any_category_of<signed char>
    {
        static const int value = DAnyCategory::cat_signed;
    };

    // any_category_of<short>
    //   trait: cat_signed: short is held inline.
    template<>
    struct any_category_of<short>
    {
        static const int value = DAnyCategory::cat_signed;
    };

    // any_category_of<int>
    //   trait: cat_signed: int is held inline.
    template<>
    struct any_category_of<int>
    {
        static const int value = DAnyCategory::cat_signed;
    };

    // any_category_of<long>
    //   trait: cat_signed: long is held inline.
    template<>
    struct any_category_of<long>
    {
        static const int value = DAnyCategory::cat_signed;
    };

    // any_category_of<long long>
    //   trait: cat_signed: long long is held inline.
    template<>
    struct any_category_of<long long>
    {
        static const int value = DAnyCategory::cat_signed;
    };

    // any_category_of<unsigned char>
    //   trait: cat_unsigned: unsigned char is held inline.
    template<>
    struct any_category_of<unsigned char>
    {
        static const int value = DAnyCategory::cat_unsigned;
    };

    // any_category_of<unsigned short>
    //   trait: cat_unsigned: unsigned short is held inline.
    template<>
    struct any_category_of<unsigned short>
    {
        static const int value = DAnyCategory::cat_unsigned;
    };

    // any_category_of<unsigned int>
    //   trait: cat_unsigned: unsigned int is held inline.
    template<>
    struct any_category_of<unsigned int>
    {
        static const int value = DAnyCategory::cat_unsigned;
    };

    // any_category_of<unsigned long>
    //   trait: cat_unsigned: unsigned long is held inline.
    template<>
    struct any_category_of<unsigned long>
    {
        static const int value = DAnyCategory::cat_unsigned;
    };

    // any_category_of<unsigned long long>
    //   trait: cat_unsigned: unsigned long long is held inline.
    template<>
    struct any_category_of<unsigned long long>
    {
        static const int value = DAnyCategory::cat_unsigned;
    };

    // any_category_of<char>
    //   trait: cat_signed or cat_unsigned, as char's signedness is, which the
    // implementation defines.
    template<>
    struct any_category_of<char>
    {
        static const int value =
            ( is_signed<char>::value
              ? DAnyCategory::cat_signed
              : DAnyCategory::cat_unsigned );
    };

    // any_category_of<wchar_t>
    //   trait: cat_signed or cat_unsigned, as wchar_t's signedness is.
    template<>
    struct any_category_of<wchar_t>
    {
        static const int value =
            ( is_signed<wchar_t>::value
              ? DAnyCategory::cat_signed
              : DAnyCategory::cat_unsigned );
    };

    // any_category_of<float>
    //   trait: cat_floating: float is held inline.
    template<>
    struct any_category_of<float>
    {
        static const int value = DAnyCategory::cat_floating;
    };

    // any_category_of<double>
    //   trait: cat_floating: double is held inline.
    template<>
    struct any_category_of<double>
    {
        static const int value = DAnyCategory::cat_floating;
    };

    // any_category_of<long double>
    //   trait: cat_floating: long double is held inline.
    template<>
    struct any_category_of<long double>
    {
        static const int value = DAnyCategory::cat_floating;
    };

    // enum types (stored via underlying integral), as at C++11
#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
    // any_category_of<Type, enable_if<...>>
    //   trait: cat_signed or cat_unsigned, as the enum's underlying type is, as
    // at C++11.
    template<typename Type>
    struct any_category_of<Type,
        typename enable_if<
            is_enum<Type>::value
        >::type>
    {
        static const int value =
            ( is_signed<
                  typename underlying_type<Type>::type
              >::value
              ? DAnyCategory::cat_signed
              : DAnyCategory::cat_unsigned );
    };
#endif  // RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE

    // any_category_of<Type*, enable_if<...>>
    //   trait: cat_pointer: a pointer to a non-const object, by partial
    // specialization, which C++98 has; a function pointer goes to the heap, as
    // at C++11.
    template<typename Type>
    struct any_category_of<Type*,
        typename enable_if<
            ( !is_function<Type>::value &&
              !is_const<Type>::value )
        >::type>
    {
        static const int value = DAnyCategory::cat_pointer;
    };

    // any_category_of<const Type*, enable_if<...>>
    //   trait: cat_cpointer: a pointer to a const object; a function pointer
    // goes to the heap.
    template<typename Type>
    struct any_category_of<const Type*,
        typename enable_if<
            !is_function<Type>::value
        >::type>
    {
        static const int value = DAnyCategory::cat_cpointer;
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // is_sbo_type
    //   trait: true if Type uses the SBO path.
    template<typename Type>
    struct is_sbo_type
    {
        static const bool value =
            ( any_category_of<Type>::value != DAnyCategory::cat_heap );
    };

    // get_tag
    //   type: tag for category-based dispatch of get<T>().
    template<int Cat>
    struct get_tag
    {};

}  // internal


//==============================================================================
// 3.  SBO STORAGE UNION
//==============================================================================

namespace internal
{

    // any_sbo
    //   union: small buffer storage with per-member constexpr
    // constructors. Each constructor initializes exactly one
    // member, satisfying constexpr union rules (C++14+).
    union any_sbo
    {
        bool               m_bool;
        long long          m_signed;
        unsigned long long m_unsigned;
        double             m_floating;
        void*              m_pointer;
        const void*        m_cpointer;

        /**
         * @brief Makes the storage holding unsigned zero.
         */
        RE_STD_CONSTEXPR
        any_sbo() RE_STD_NOEXCEPT
            : m_unsigned(0)
        {}

        /**
         * @brief Makes the storage holding a bool, in m_bool.
         *
         * @note    The unnamed category argument only tells the overloads
         *          apart; each initializes one member, as a constexpr union
         *          needs.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        any_sbo(
            bool _v,
            DAnyCategory::Value
        ) RE_STD_NOEXCEPT
            : m_bool(_v)
        {}

        /**
         * @brief Makes the storage holding a signed integral, widened to long
         *        long, in m_signed.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        any_sbo(
            long long _v,
            DAnyCategory::Value
        ) RE_STD_NOEXCEPT
            : m_signed(_v)
        {}

        /**
         * @brief Makes the storage holding an unsigned integral, widened to
         *        unsigned long long, in m_unsigned.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        any_sbo(
            unsigned long long _v,
            DAnyCategory::Value
        ) RE_STD_NOEXCEPT
            : m_unsigned(_v)
        {}

        /**
         * @brief Makes the storage holding a floating-point value, as a double,
         *        in m_floating.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        any_sbo(
            double _v,
            DAnyCategory::Value
        ) RE_STD_NOEXCEPT
            : m_floating(_v)
        {}

        /**
         * @brief Makes the storage holding a pointer, as void*, in m_pointer.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        any_sbo(
            void* _v,
            DAnyCategory::Value
        ) RE_STD_NOEXCEPT
            : m_pointer(_v)
        {}

        /**
         * @brief Makes the storage holding a pointer to const, as const void*,
         *        in m_cpointer.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        any_sbo(
            const void* _v,
            DAnyCategory::Value
        ) RE_STD_NOEXCEPT
            : m_cpointer(_v)
        {}
    };

}  // internal


//==============================================================================
// 4.  HEAP CONTROL BLOCK
//==============================================================================

#if RE_STD_HAS_HEADER_NEW

namespace internal
{

    // any_heap_ops
    //   struct: type-erased operations table for heap storage.
    struct any_heap_ops
    {
        void  (*m_destroy)(void*);
        void* (*m_clone)(const void*);
    };

    /**
     * @brief Destroys the Type at _p and frees it: the heap operation table's
     *        destroy.
     *
     * @param[in] _p  the stored value.
     */
    template<typename Type>
    static
    void
    heap_destroy(
        void* _p
    )
    {
        delete static_cast<Type*>(_p);

        return;
    }

    /**
     * @brief Copies the Type at _p into a new heap object: the heap operation
     *        table's clone.
     *
     * @param[in] _p  the stored value.
     * @return the copy; throws what new and Type's copy constructor throw.
     */
    template<typename Type>
    static
    void*
    heap_clone(
        const void* _p
    )
    {
        return new Type(*static_cast<const Type*>(_p));
    }

    /**
     * @brief Returns the heap operation table for Type.
     *
     * @note    A local static, made on first use; from C++11 that is
     *          thread-safe ([stmt.dcl]/4).
     *
     * @return the table, which lives as long as the program.
     */
    template<typename Type>
    const any_heap_ops*
    any_heap_ops_for()
    {
        static const any_heap_ops ops =
        {
            &heap_destroy<Type>,
            &heap_clone<Type>
        };

        return &ops;
    }

}  // internal

#endif  // RE_STD_HAS_HEADER_NEW


//==============================================================================
// 5.  ANY CLASS
//==============================================================================

// any
//   class: type-erased value container. Constexpr for SBO
// types (trivial scalars, enums, pointers). Runtime-only for
// heap types (class types, containers, aggregates).
class any
{
    // ---- safe-bool idiom (C++98/03) ----------------------------------

#if (!RE_STD_LANG_IS_CPP11_OR_HIGHER)
private:
    // safe_bool_member
    //   type: pointer-to-member used for the safe-bool idiom.
    // Prevents implicit conversion to int while allowing
    // boolean contexts.
    typedef void (any::*safe_bool_type)() const;

    /**
     * @brief Does nothing: its address is the true value of the safe-bool idiom
     *        (C++98/03).
     */
    void m_safe_bool_fn() const
    {
        return;
    }
#endif

public:
    /**
     * @brief Makes an empty any.
     */
    RE_STD_CONSTEXPR any() RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_empty),
          m_type_id(RE_STD_NULLPTR),
          m_sbo()
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    // =================================================================
    // CONSTRUCTORS: C++11+ (SFINAE-dispatched templates)
    // =================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an any holding a bool, in the small buffer.
     *
     * @param[in] _v  the value.
     */
    RE_STD_CONSTEXPR any(
        bool _v
    ) RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_bool),
          m_type_id(any_type_id_of<bool>::value),
          m_sbo(_v, DAnyCategory::cat_bool)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a signed integral other than bool, in the
     *        small buffer as a long long.
     *
     * @param[in] _v  the value.
     */
    template<typename Type,
             typename enable_if<
                 ( is_integral<Type>::value  &&
                   is_signed<Type>::value    &&
                   !is_same<Type, bool>::value ),
                 int>::type = 0>
    RE_STD_CONSTEXPR any(
        Type _v
    ) RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_signed),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<long long>(_v), DAnyCategory::cat_signed)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding an unsigned integral other than bool, in the
     *        small buffer as an unsigned long long.
     *
     * @param[in] _v  the value.
     */
    template<typename Type,
             typename enable_if<
                 ( is_integral<Type>::value  &&
                   is_unsigned<Type>::value  &&
                   !is_same<Type, bool>::value ),
                 int>::type = 0>
    RE_STD_CONSTEXPR any(
        Type _v
    ) RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_unsigned),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<unsigned long long>(_v),
                DAnyCategory::cat_unsigned)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a floating-point value, in the small buffer
     *        as a double.
     *
     * @warning Held as a double: a long double wider than double loses
     *          precision.
     *
     * @param[in] _v  the value.
     */
    template<typename Type,
             typename enable_if<
                 is_floating_point<Type>::value,
                 int
             >::type = 0>
    RE_STD_CONSTEXPR any(
        Type _v
    ) RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_floating),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<double>(_v),
                DAnyCategory::cat_floating)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
    /**
     * @brief Makes an any holding an enum, in the small buffer as its
     *        underlying value.
     *
     * @param[in] _v  the value.
     */
    template<typename Type,
             typename enable_if<
                 is_enum<Type>::value,
                 int
             >::type = 0>
    RE_STD_CONSTEXPR any(
        Type _v
    ) RE_STD_NOEXCEPT
        : m_category(static_cast<DAnyCategory::Value>(
                         internal::any_category_of<Type>::value)),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<unsigned long long>(
                    static_cast<
                        typename underlying_type<Type>::type>(_v)),
                static_cast<DAnyCategory::Value>(
                    internal::any_category_of<Type>::value))
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}
#endif  // RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE

    /**
     * @brief Makes an any holding a pointer to non-const, in the small buffer;
     *        a function pointer goes to the heap constructor.
     *
     * @param[in] _v  the pointer.
     */
    template<typename Type,
             typename enable_if<
                 ( is_pointer<Type>::value  &&
                   !is_const<
                       typename remove_pointer<Type>::type
                   >::value                 &&
                   !is_function<
                       typename remove_pointer<Type>::type
                   >::value ),
                 int>::type = 0>
    RE_STD_CONSTEXPR any(
        Type _v
    ) RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_pointer),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<void*>(_v),
                DAnyCategory::cat_pointer)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a pointer to const, in the small buffer; a
     *        function pointer goes to the heap constructor.
     *
     * @param[in] _v  the pointer.
     */
    template<typename Type,
             typename enable_if<
                 ( is_pointer<Type>::value  &&
                   is_const<
                       typename remove_pointer<Type>::type
                   >::value                 &&
                   !is_function<
                       typename remove_pointer<Type>::type
                   >::value ),
                 int>::type = 0>
    RE_STD_CONSTEXPR any(
        Type _v
    ) RE_STD_NOEXCEPT
        : m_category(DAnyCategory::cat_cpointer),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<const void*>(_v),
                DAnyCategory::cat_cpointer)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

#if RE_STD_HAS_HEADER_NEW
    /**
     * @brief Makes an any holding a copy of _v on the heap: every type the
     *        small buffer does not take.
     *
     * @note    A function pointer is a pointer the pointer constructors refuse,
     *          so it is taken here; without that it would convert to bool.
     *
     * @param[in] _v  the value to copy.
     */
    template<typename Type,
             typename enable_if<
                 ( !is_integral<Type>::value        &&
                   !is_floating_point<Type>::value  &&
                   !is_enum<Type>::value            &&
                   ( !is_pointer<Type>::value ||
                     is_function<
                         typename remove_pointer<Type>::type
                     >::value ) ),
                 int
             >::type = 0>
    any(
        const Type& _v
    )
        : m_category(DAnyCategory::cat_heap),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(),
          m_heap(new Type(_v)),
          m_heap_ops(internal::any_heap_ops_for<Type>())
    {}

    /**
     * @brief Makes an any holding _v on the heap, moved there: a temporary, or
     *        what std::move gives.
     *
     * @note    An lvalue makes Type a reference, and a const temporary makes it
     *          const; both are the constructor's above.
     *
     * @param[in] _v  the value to move from.
     */
    template<typename Type,
             typename enable_if<
                 ( !is_lvalue_reference<Type>::value  &&
                   !is_const<Type>::value             &&
                   !is_same<Type, any>::value         &&
                   !is_integral<Type>::value          &&
                   !is_floating_point<Type>::value    &&
                   !is_enum<Type>::value              &&
                   ( !is_pointer<Type>::value ||
                     is_function<
                         typename remove_pointer<Type>::type
                     >::value ) ),
                 int
             >::type = 0>
    any(
        Type&& _v
    )
        : m_category(DAnyCategory::cat_heap),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(),
          m_heap(new Type(static_cast<Type&&>(_v))),
          m_heap_ops(internal::any_heap_ops_for<Type>())
    {}
#endif  // RE_STD_HAS_HEADER_NEW

    // =================================================================
    // CONSTRUCTORS: C++98/03 (explicit per-type overloads)
    // =================================================================

#else  // C++98/03

    /**
     * @brief Makes an any holding a bool, in the small buffer (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        bool _v
    )
        : m_category(DAnyCategory::cat_bool),
          m_type_id(any_type_id_of<bool>::value),
          m_sbo(_v, DAnyCategory::cat_bool)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    // ---- signed integrals --------------------------------------------

    /**
     * @brief Makes an any holding a signed char, in the small buffer as a long
     *        long (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        signed char _v
    )
        : m_category(DAnyCategory::cat_signed),
          m_type_id(any_type_id_of<signed char>::value),
          m_sbo(static_cast<long long>(_v), DAnyCategory::cat_signed)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a short, in the small buffer as a long long
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        short _v
    )
        : m_category(DAnyCategory::cat_signed),
          m_type_id(any_type_id_of<short>::value),
          m_sbo(static_cast<long long>(_v), DAnyCategory::cat_signed)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a int, in the small buffer as a long long
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        int _v
    )
        : m_category(DAnyCategory::cat_signed),
          m_type_id(any_type_id_of<int>::value),
          m_sbo(static_cast<long long>(_v), DAnyCategory::cat_signed)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a long, in the small buffer as a long long
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        long _v
    )
        : m_category(DAnyCategory::cat_signed),
          m_type_id(any_type_id_of<long>::value),
          m_sbo(static_cast<long long>(_v), DAnyCategory::cat_signed)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a long long, in the small buffer as a long
     *        long (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        long long _v
    )
        : m_category(DAnyCategory::cat_signed),
          m_type_id(any_type_id_of<long long>::value),
          m_sbo(_v, DAnyCategory::cat_signed)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    // ---- unsigned integrals ------------------------------------------

    /**
     * @brief Makes an any holding an unsigned char, in the small buffer
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        unsigned char _v
    )
        : m_category(DAnyCategory::cat_unsigned),
          m_type_id(any_type_id_of<unsigned char>::value),
          m_sbo(static_cast<unsigned long long>(_v),
                DAnyCategory::cat_unsigned)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding an unsigned short, in the small buffer
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        unsigned short _v
    )
        : m_category(DAnyCategory::cat_unsigned),
          m_type_id(any_type_id_of<unsigned short>::value),
          m_sbo(static_cast<unsigned long long>(_v),
                DAnyCategory::cat_unsigned)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding an unsigned int, in the small buffer
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        unsigned int _v
    )
        : m_category(DAnyCategory::cat_unsigned),
          m_type_id(any_type_id_of<unsigned int>::value),
          m_sbo(static_cast<unsigned long long>(_v),
                DAnyCategory::cat_unsigned)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding an unsigned long, in the small buffer
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        unsigned long _v
    )
        : m_category(DAnyCategory::cat_unsigned),
          m_type_id(any_type_id_of<unsigned long>::value),
          m_sbo(static_cast<unsigned long long>(_v),
                DAnyCategory::cat_unsigned)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding an unsigned long long, in the small buffer
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        unsigned long long _v
    )
        : m_category(DAnyCategory::cat_unsigned),
          m_type_id(any_type_id_of<unsigned long long>::value),
          m_sbo(_v, DAnyCategory::cat_unsigned)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    // ---- char and wchar_t (platform-dependent signedness) ------------

    /**
     * @brief Makes an any holding a char, in the small buffer (C++98/03).
     *
     * @note    char may be signed or unsigned; any_category_of picks the
     *          category, and the type's identity is kept.
     *
     * @param[in] _v  the value.
     */
    any(
        char _v
    )
        : m_category(static_cast<DAnyCategory::Value>(
                         internal::any_category_of<char>::value)),
          m_type_id(any_type_id_of<char>::value),
          m_sbo(static_cast<long long>(_v),
                static_cast<DAnyCategory::Value>(
                    internal::any_category_of<char>::value))
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a wchar_t, in the small buffer (C++98/03).
     *
     * @note    wchar_t may be signed or unsigned; any_category_of picks the
     *          category, and the type's identity is kept.
     *
     * @param[in] _v  the value.
     */
    any(
        wchar_t _v
    )
        : m_category(static_cast<DAnyCategory::Value>(
                         internal::any_category_of<wchar_t>::value)),
          m_type_id(any_type_id_of<wchar_t>::value),
          m_sbo(static_cast<long long>(_v),
                static_cast<DAnyCategory::Value>(
                    internal::any_category_of<wchar_t>::value))
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    // ---- floating point ----------------------------------------------

    /**
     * @brief Makes an any holding a float, in the small buffer as a double
     *        (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        float _v
    )
        : m_category(DAnyCategory::cat_floating),
          m_type_id(any_type_id_of<float>::value),
          m_sbo(static_cast<double>(_v),
                DAnyCategory::cat_floating)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a double, in the small buffer (C++98/03).
     *
     * @param[in] _v  the value.
     */
    any(
        double _v
    )
        : m_category(DAnyCategory::cat_floating),
          m_type_id(any_type_id_of<double>::value),
          m_sbo(_v, DAnyCategory::cat_floating)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a long double, in the small buffer as a
     *        double (C++98/03).
     *
     * @warning Held as a double: a long double wider than double loses
     *          precision.
     *
     * @param[in] _v  the value.
     */
    any(
        long double _v
    )
        : m_category(DAnyCategory::cat_floating),
          m_type_id(any_type_id_of<long double>::value),
          m_sbo(static_cast<double>(_v),
                DAnyCategory::cat_floating)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
    /**
     * @brief Makes an any holding an enum, in the small buffer as its
     *        underlying value (C++98/03).
     *
     * @note    The second, defaulted parameter admits enums only; without it an
     *          enum would reach the heap constructor, an exact match, ahead of
     *          the integral ones.
     *
     * @param[in] _v  the value.
     */
    template<typename Type>
    any(
        Type _v,
        typename enable_if<is_enum<Type>::value, int>::type = 0
    )
        : m_category(static_cast<DAnyCategory::Value>(
                         internal::any_category_of<Type>::value)),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(static_cast<unsigned long long>(
                    static_cast<
                        typename underlying_type<Type>::type>(_v)),
                static_cast<DAnyCategory::Value>(
                    internal::any_category_of<Type>::value))
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}
#endif  // RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE

    /**
     * @brief Makes an any holding a pointer to non-const, in the small buffer
     *        (C++98/03).
     *
     * @note    Deduction on Type* takes pointers only. A function pointer
     *          cannot become a void*, so the defaulted parameter takes it out
     *          of overload resolution and it reaches the heap constructor, as
     *          at C++11.
     *
     * @param[in] _v  the pointer.
     */
    template<typename Type>
    any(
        Type* _v,
        typename enable_if<!is_function<Type>::value, int>::type = 0
    )
        : m_category(DAnyCategory::cat_pointer),
          m_type_id(any_type_id_of<Type*>::value),
          m_sbo(static_cast<void*>(_v),
                DAnyCategory::cat_pointer)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

    /**
     * @brief Makes an any holding a pointer to const, in the small buffer
     *        (C++98/03); a function pointer goes to the heap constructor.
     *
     * @param[in] _v  the pointer.
     */
    template<typename Type>
    any(
        const Type* _v,
        typename enable_if<!is_function<Type>::value, int>::type = 0
    )
        : m_category(DAnyCategory::cat_cpointer),
          m_type_id(any_type_id_of<const Type*>::value),
          m_sbo(static_cast<const void*>(_v),
                DAnyCategory::cat_cpointer)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(RE_STD_NULLPTR)
#endif
    {}

#if RE_STD_HAS_HEADER_NEW
    /**
     * @brief Makes an any holding a copy of _v on the heap (C++98/03).
     *
     * @note    Unconstrained but for enums: overload resolution prefers the
     *          exact non-template constructors for the small buffer's types,
     *          and the pointer constructors are more specialized, so only class
     *          types, containers and function pointers reach it.
     *
     * @param[in] _v  the value to copy.
     */
    template<typename Type>
    any(
        const Type& _v
#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
        , typename enable_if<!is_enum<Type>::value, int>::type = 0
#endif
    )
        : m_category(DAnyCategory::cat_heap),
          m_type_id(any_type_id_of<Type>::value),
          m_sbo(),
          m_heap(new Type(_v)),
          m_heap_ops(internal::any_heap_ops_for<Type>())
    {}
#endif  // RE_STD_HAS_HEADER_NEW

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER (constructors)

    // =================================================================
    // COPY / MOVE / DESTRUCTOR (shared across all tiers)
    // =================================================================

    /**
     * @brief Copies _other: its value copied, a heap value through its clone.
     *
     * @note    constexpr from C++20, with the destructor; the heap path runs
     *          only for a heap value, which no constant expression has.
     *
     * @param[in] _other  the any to copy.
     */
    RE_STD_CONSTEXPR_CPP20
    any(
        const any& _other
    )
        : m_category(_other.m_category),
          m_type_id(_other.m_type_id),
          m_sbo(_other.m_sbo)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(RE_STD_NULLPTR),
          m_heap_ops(_other.m_heap_ops)
#endif
    {
#if RE_STD_HAS_HEADER_NEW
        if ( (_other.m_category == DAnyCategory::cat_heap)  &&
             (_other.m_heap != RE_STD_NULLPTR)              &&
             (_other.m_heap_ops != RE_STD_NULLPTR) )
        {
            m_heap = m_heap_ops->m_clone(_other.m_heap);
        }
#endif
    }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Moves from _other: its value, a heap value's pointer taken over
     *        (C++11 and later).
     *
     * @param[in] _other  the any to move from.
     * @post   _other is empty.
     */
    RE_STD_CONSTEXPR_CPP20
    any(
        any&& _other
    ) RE_STD_NOEXCEPT
        : m_category(_other.m_category),
          m_type_id(_other.m_type_id),
          m_sbo(_other.m_sbo)
#if RE_STD_HAS_HEADER_NEW
        , m_heap(_other.m_heap),
          m_heap_ops(_other.m_heap_ops)
#endif
    {
        _other.m_category = DAnyCategory::cat_empty;
        _other.m_type_id  = RE_STD_NULLPTR;
#if RE_STD_HAS_HEADER_NEW
        _other.m_heap     = RE_STD_NULLPTR;
        _other.m_heap_ops = RE_STD_NULLPTR;
#endif
    }

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Copy-assigns: copies _other's value, a heap value through its
     *        clone, and then lets go of its own.
     *
     * @note    A copy that throws leaves *this as it was ([any.assign]).
     *
     * @param[in] _other  the any to copy.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    any& operator=(
        const any& _other
    )
    {
        if (this != &_other)
        {
            any copy(_other);

            swap(copy);
        }

        return *this;
    }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Move-assigns: resets, then takes _other's value, a heap value's
     *        pointer taken over (C++11 and later).
     *
     * @param[in] _other  the any to move from.
     * @post   _other is empty, unless it is *this.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    any& operator=(
        any&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();

            m_category        = _other.m_category;
            m_type_id         = _other.m_type_id;
            m_sbo             = _other.m_sbo;

#if RE_STD_HAS_HEADER_NEW
            m_heap            = _other.m_heap;
            m_heap_ops        = _other.m_heap_ops;
            _other.m_heap     = RE_STD_NULLPTR;
            _other.m_heap_ops = RE_STD_NULLPTR;
#endif

            _other.m_category = DAnyCategory::cat_empty;
            _other.m_type_id  = RE_STD_NULLPTR;
        }

        return *this;
    }

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Destroys the value held, by reset().
     *
     * @note    constexpr from C++20, which makes any a literal type.
     */
    RE_STD_CONSTEXPR_CPP20
    ~any()
    {
        reset();
    }

    // =================================================================
    // OBSERVERS
    // =================================================================
    //   constexpr from C++14 (RE_STD_CONSTEXPR_CPP14). Before C++20 any is not
    // a literal type - its destructor is user-provided and can't be
    // constexpr - and C++11 requires the class of a constexpr member function
    // to be one; C++14 dropped that rule.

    /**
     * @brief Tests whether the any holds a value.
     *
     * @return true when the category is not cat_empty.
     */
    RE_STD_CONSTEXPR_CPP14
    bool has_value() const RE_STD_NOEXCEPT
    {
        return (m_category != DAnyCategory::cat_empty);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Tests whether the any holds a value; explicit, so it converts only
     *        in a boolean context (C++11 and later).
     *
     * @return has_value().
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return has_value();
    }
#else
    /**
     * @brief Tests whether the any holds a value, by the safe-bool idiom
     *        (C++98/03): no implicit conversion to int, but usable in if, while
     *        and &&.
     *
     * @return a non-null pointer to member when the any holds a value, else
     *         null.
     */
    operator safe_bool_type() const
    {
        return has_value() ? &any::m_safe_bool_fn : RE_STD_NULLPTR;
    }
#endif

    /**
     * @brief Returns where and as what the value is held.
     *
     * @return the DAnyCategory, cat_empty when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    DAnyCategory::Value category() const RE_STD_NOEXCEPT
    {
        return m_category;
    }

    /**
     * @brief Returns the identity of the type held.
     *
     * @return the type's any_type_id, or null when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    any_type_id type() const RE_STD_NOEXCEPT
    {
        return m_type_id;
    }

    /**
     * @brief Tests whether the value held was made from a Type.
     *
     * @return true when type() is any_type_id_of<Type>::value.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    bool holds() const RE_STD_NOEXCEPT
    {
        return (m_type_id == any_type_id_of<Type>::value);
    }

    /**
     * @brief Tests whether the value is held in the small buffer.
     *
     * @return true when the any holds a value not on the heap.
     */
    RE_STD_CONSTEXPR_CPP14
    bool is_sbo() const RE_STD_NOEXCEPT
    {
        return ( (m_category != DAnyCategory::cat_empty) &&
                 (m_category != DAnyCategory::cat_heap) );
    }

    // =================================================================
    // TYPED RETRIEVAL: get<T>()
    // =================================================================
    //
    // C++11+: SFINAE-dispatched overloads, one per SBO category
    //         plus heap const/mutable overloads.
    //
    // C++98:  Tag-dispatched via internal::get_tag. A single
    //         public get<T>() delegates to private m_get_impl<T>()
    //         overloads keyed by the type's SBO category.

    // =================================================================
    // C++11+ path: SFINAE-dispatched get<T>()
    // =================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Returns the bool held in the small buffer, as a Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the bool.
     */
    template<typename Type,
             typename enable_if<
                 is_same<Type, bool>::value,
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return m_sbo.m_bool;
    }

    /**
     * @brief Returns a signed integral held in the small buffer, as a Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the long long, cast to Type.
     */
    template<typename Type,
             typename enable_if<
                 ( is_integral<Type>::value  &&
                   is_signed<Type>::value    &&
                   !is_same<Type, bool>::value ),
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return static_cast<Type>(m_sbo.m_signed);
    }

    /**
     * @brief Returns an unsigned integral held in the small buffer, as a Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the unsigned long long, cast to Type.
     */
    template<typename Type,
             typename enable_if<
                 ( is_integral<Type>::value  &&
                   is_unsigned<Type>::value  &&
                   !is_same<Type, bool>::value ),
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return static_cast<Type>(m_sbo.m_unsigned);
    }

    /**
     * @brief Returns a floating-point value held in the small buffer, as a
     *        Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the double, cast to Type.
     */
    template<typename Type,
             typename enable_if<
                 is_floating_point<Type>::value,
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return static_cast<Type>(m_sbo.m_floating);
    }

#if RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE
    /**
     * @brief Returns an enum held in the small buffer, as a Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the underlying value, cast to Type.
     */
    template<typename Type,
             typename enable_if<
                 is_enum<Type>::value,
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return static_cast<Type>(
            static_cast<
                typename underlying_type<Type>::type>(m_sbo.m_unsigned));
    }
#endif  // RE_STD_HAS_IS_ENUM && RE_STD_HAS_UNDERLYING_TYPE

    /**
     * @brief Returns a pointer to non-const held in the small buffer, as a
     *        Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the void*, cast to Type.
     */
    template<typename Type,
             typename enable_if<
                 ( is_pointer<Type>::value  &&
                   !is_const<
                       typename remove_pointer<Type>::type
                   >::value                 &&
                   !is_function<
                       typename remove_pointer<Type>::type
                   >::value ),
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return static_cast<Type>(m_sbo.m_pointer);
    }

    /**
     * @brief Returns a pointer to const held in the small buffer, as a Type.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the const void*, cast to Type.
     */
    template<typename Type,
             typename enable_if<
                 ( is_pointer<Type>::value  &&
                   is_const<
                       typename remove_pointer<Type>::type
                   >::value                 &&
                   !is_function<
                       typename remove_pointer<Type>::type
                   >::value ),
                 int
             >::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Type get() const RE_STD_NOEXCEPT
    {
        return static_cast<Type>(m_sbo.m_cpointer);
    }

    // ---- heap (const and mutable) ------------------------------------

#if RE_STD_HAS_HEADER_NEW

    /**
     * @brief Returns the Type held on the heap.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a Type on the heap.
     * @return a const reference to it.
     */
    template<typename Type,
             typename enable_if<
                 ( !is_integral<Type>::value        &&
                   !is_floating_point<Type>::value  &&
                   !is_enum<Type>::value            &&
                   !is_pointer<Type>::value ),
                 int>::type = 0>
    const Type& get() const
    {
        return *static_cast<const Type*>(m_heap);
    }

    /**
     * @brief Returns the Type held on the heap, to change.
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a Type on the heap.
     * @return a reference to it.
     */
    template<typename Type,
             typename enable_if<
                 ( !is_integral<Type>::value        &&
                   !is_floating_point<Type>::value  &&
                   !is_enum<Type>::value            &&
                   !is_pointer<Type>::value ),
                 int>::type = 0>
    Type& get()
    {
        return *static_cast<Type*>(m_heap);
    }

#endif  // RE_STD_HAS_HEADER_NEW

    // =================================================================
    // C++98/03 path: tag-dispatched get<T>()
    // =================================================================

#else  // C++98/03

    /**
     * @brief Returns the value held, as a Type, by tag dispatch on Type's
     *        category (C++98/03).
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a value of Type's category.
     * @return the value, by copy.
     */
    template<typename Type>
    Type get() const
    {
        return m_get_impl<Type>(internal::get_tag<
                                  internal::any_category_of<Type>::value>());
    }

#if RE_STD_HAS_HEADER_NEW
    /**
     * @brief Returns the Type held on the heap, to change (C++98/03).
     *
     * @note    get does not check; any_cast is the checked way.
     *
     * @pre The any holds a Type on the heap.
     * @return a reference to it.
     */
    template<typename Type>
    Type& get_mut()
    {
        return *static_cast<Type*>(m_heap);
    }
#endif  // RE_STD_HAS_HEADER_NEW

private:
    // ---- m_get_impl: tag-dispatched overloads ------------------------

    /**
     * @brief Returns a bool held in the small buffer, as a Type: get's case for
     *        that category.
     *
     * @return the bool, cast to Type.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_bool>
    ) const
    {
        return static_cast<Type>(m_sbo.m_bool);
    }

    /**
     * @brief Returns a signed integral held in the small buffer, as a Type:
     *        get's case for that category.
     *
     * @return the long long, cast to Type.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_signed>
    ) const
    {
        return static_cast<Type>(m_sbo.m_signed);
    }

    /**
     * @brief Returns an unsigned integral held in the small buffer, as a Type:
     *        get's case for that category.
     *
     * @return the unsigned long long, cast to Type.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_unsigned>
    ) const
    {
        return static_cast<Type>(m_sbo.m_unsigned);
    }

    /**
     * @brief Returns a floating-point value held in the small buffer, as a
     *        Type: get's case for that category.
     *
     * @return the double, cast to Type.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_floating>
    ) const
    {
        return static_cast<Type>(m_sbo.m_floating);
    }

    /**
     * @brief Returns a pointer to non-const held in the small buffer, as a
     *        Type: get's case for that category.
     *
     * @return the void*, cast to Type.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_pointer>
    ) const
    {
        return static_cast<Type>(m_sbo.m_pointer);
    }

    /**
     * @brief Returns a pointer to const held in the small buffer, as a Type:
     *        get's case for that category.
     *
     * @return the const void*, cast to Type.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_cpointer>
    ) const
    {
        return static_cast<Type>(m_sbo.m_cpointer);
    }

#if RE_STD_HAS_HEADER_NEW
    /**
     * @brief Returns the Type held on the heap: get's heap case.
     *
     * @return a copy of it.
     */
    template<typename Type>
    Type m_get_impl(
        internal::get_tag<DAnyCategory::cat_heap>
    ) const
    {
        return *static_cast<const Type*>(m_heap);
    }
#endif  // RE_STD_HAS_HEADER_NEW

public:

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER (get)

    // =================================================================
    // TYPED RETRIEVAL: get_ref<T>() (heap types)
    // =================================================================
    // returns a reference to the heap-stored value. Only valid
    // when the any holds a heap-allocated value of type Type.
    // Used by any_cast pointer and reference overloads.

#if RE_STD_HAS_HEADER_NEW

    /**
     * @brief Returns the Type held on the heap, for any_cast's pointer and
     *        reference forms.
     *
     * @pre The any holds a Type on the heap.
     * @return a reference to it.
     */
    template<typename Type>
    Type& get_ref()
    {
        return *static_cast<Type*>(m_heap);
    }

    /**
     * @brief Returns the Type held on the heap of a const any, for any_cast's
     *        pointer and reference forms.
     *
     * @pre The any holds a Type on the heap.
     * @return a const reference to it.
     */
    template<typename Type>
    const Type& get_ref() const
    {
        return *static_cast<const Type*>(m_heap);
    }

#endif  // RE_STD_HAS_HEADER_NEW

    // =================================================================
    // MODIFIERS
    // =================================================================

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

    /**
     * @brief Replaces the value with a Type built from _args, for a Type the
     *        small buffer holds (C++11 and later).
     *
     * @param[in] _args  Type's constructor's arguments, forwarded.
     */
    template<typename Type,
             typename... Args,
             typename enable_if<
                 ( internal::any_category_of<Type>::value !=
                   DAnyCategory::cat_heap ),
                 int>::type = 0>
    void emplace(
        Args&&... _args
    )
    {
        *this = any(Type(static_cast<Args&&>(_args)...));

        return;
    }

#if RE_STD_HAS_HEADER_NEW

    /**
     * @brief Replaces the value with a Type built on the heap from _args.
     *
     * @warning A construction that throws leaves the any empty: reset() runs
     *          first.
     *
     * @param[in] _args  Type's constructor's arguments, forwarded.
     */
    template<typename Type,
             typename... Args,
             typename enable_if<
                 ( internal::any_category_of<Type>::value ==
                   DAnyCategory::cat_heap ),
                 int>::type = 0>
    void emplace(
        Args&&... _args
    )
    {
        reset();

        m_heap     = new Type(static_cast<Args&&>(_args)...);
        m_heap_ops = internal::any_heap_ops_for<Type>();
        m_category = DAnyCategory::cat_heap;
        m_type_id  = any_type_id_of<Type>::value;

        return;
    }

    /**
     * @brief Replaces the value with a Type built on the heap from an
     *        initializer list and _args.
     *
     * @warning A construction that throws leaves the any empty: reset() runs
     *          first.
     *
     * @param[in] _il    the initializer list.
     * @param[in] _args  the rest of Type's constructor's arguments, forwarded.
     */
    template<typename Type,
             typename U,
             typename... Args,
             typename enable_if<
                 ( internal::any_category_of<Type>::value ==
                   DAnyCategory::cat_heap ),
                 int>::type = 0>
    void emplace(
        std::initializer_list<U> _il,
        Args&&...                _args
    )
    {
        reset();

        m_heap = new Type(_il,
                          static_cast<Args&&>(_args)...);
        m_heap_ops = internal::any_heap_ops_for<Type>();
        m_category = DAnyCategory::cat_heap;
        m_type_id  = any_type_id_of<Type>::value;

        return;
    }

#endif  // RE_STD_HAS_HEADER_NEW
#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES

    /**
     * @brief Destroys the value held, a heap value through its destroy, and
     *        leaves the any empty.
     *
     * @post has_value() is false.
     */
    RE_STD_CONSTEXPR_CPP20
    void reset() RE_STD_NOEXCEPT
    {
#if RE_STD_HAS_HEADER_NEW
        if ( (m_category == DAnyCategory::cat_heap)  &&
             (m_heap != RE_STD_NULLPTR)              &&
             (m_heap_ops != RE_STD_NULLPTR) )
        {
            m_heap_ops->m_destroy(m_heap);
            m_heap     = RE_STD_NULLPTR;
            m_heap_ops = RE_STD_NULLPTR;
        }
#endif

        m_category = DAnyCategory::cat_empty;
        m_type_id  = RE_STD_NULLPTR;

        return;
    }

    /**
     * @brief Exchanges the values of this any and _other. A heap value stays
     *        where it is, so a pointer to it is still one.
     *
     * @param[in,out] _other  the any to exchange with.
     */
    RE_STD_CONSTEXPR_CPP20
    void swap(
        any& _other
    ) RE_STD_NOEXCEPT
    {
        const DAnyCategory::Value category = m_category;
        const any_type_id         type_id  = m_type_id;
        const internal::any_sbo   sbo      = m_sbo;

        m_category        = _other.m_category;
        m_type_id         = _other.m_type_id;
        m_sbo             = _other.m_sbo;
        _other.m_category = category;
        _other.m_type_id  = type_id;
        _other.m_sbo      = sbo;

#if RE_STD_HAS_HEADER_NEW
        void* const                         heap     = m_heap;
        const internal::any_heap_ops* const heap_ops = m_heap_ops;

        m_heap            = _other.m_heap;
        m_heap_ops        = _other.m_heap_ops;
        _other.m_heap     = heap;
        _other.m_heap_ops = heap_ops;
#endif

        return;
    }

private:
    DAnyCategory::Value m_category;
    any_type_id         m_type_id;
    internal::any_sbo   m_sbo;

#if RE_STD_HAS_HEADER_NEW
    void*                         m_heap;
    const internal::any_heap_ops* m_heap_ops;
#endif
};

}  // re_std

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG


#endif  // RE_STD_ANY_HPP
