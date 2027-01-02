/*******************************************************************************
* djinterp [meta]                               fixed_string_tests_structure.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/fixed_string_tests_structure.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <type_traits>  // std::is_same_v, std::is_array_v, std::extent_v
// djinterp
#include "fixed_string_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_fixed_string_layout
  The object's shape in memory.
  Tests the following:
  - the payload IS the object: sizeof(DFixedString<N>) is exactly N, with
    no padding, no bookkeeping and no hidden length field, so the type
    costs nothing beyond the literal it carries
  - the member is a genuine char[N], not a pointer and not a decayed
    array, and its extent tracks the template argument
  - alignment is a char's, so the type may sit anywhere
  - the payload is PUBLIC and NOT mutable - both are structural-type
    requirements, and the second is checked by observing that a const
    object's bytes are const, which a mutable member would not be
*/
bool
tests_fixed_string_layout()
{
    bool ok = true;

    // the payload is the whole object, at every length
    D_FS_CHECK(ok,
               sizeof(DFixedString<1>) == 1);
    D_FS_CHECK(ok,
               sizeof(DFixedString<4>) == 4);
    D_FS_CHECK(ok,
               sizeof(DFixedString<32>) == 32);
    D_FS_CHECK(ok,
               sizeof(fs_abc) == 4);
    D_FS_CHECK(ok,
               sizeof(fs_abc) == sizeof(fs_abc.m_data));

    // a real array member, of the right extent
    D_FS_CHECK(ok,
               std::is_same_v<decltype(DFixedString<4>::m_data), char[4]>);
    D_FS_CHECK(ok,
               std::is_array_v<decltype(DFixedString<4>::m_data)>);
    D_FS_CHECK(ok,
               std::extent_v<decltype(DFixedString<4>::m_data)> == 4);
    D_FS_CHECK(ok,
               std::extent_v<decltype(DFixedString<32>::m_data)> == 32);
    D_FS_CHECK(ok,
               std::is_same_v<
                       std::remove_extent_t<
                           decltype(DFixedString<4>::m_data)>,
                       char>);

    // char alignment, standard layout, and genuinely stateful
    D_FS_CHECK(ok,
               alignof(DFixedString<4>) == alignof(char));
    D_FS_CHECK(ok,
               std::is_standard_layout_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               !std::is_empty_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_class_v<DFixedString<4>>);

    // the payload is public - that this line compiles is the claim - and
    // it is not mutable, so a const object's bytes are const
    D_FS_CHECK(ok,
               fs_abc.m_data[0] == 'a');
    D_FS_CHECK(ok,
               std::is_const_v<
                       std::remove_reference_t<decltype(fs_abc.m_data[0])>>);

    return ok;
}

/*
tests_fixed_string_structural_requirements
  The properties that make DFixedString usable as a class-type NTTP.
  Tests the following:
  - every special member the standard cares about is trivial or absent:
    trivially copy- and move-constructible, trivially copy- and
    move-assignable, trivially destructible, no virtuals
  - it is trivially copyable but NOT trivial, and the difference is the
    point: the user-provided constructor removes the implicit default
    constructor, so there is no way to produce an uninitialised payload
  - for the same reason it is not an aggregate, so brace-init goes
    through the constructor rather than around it
  - the constructor is not explicit, so a literal converts implicitly
  - the constructor binds _N EXACTLY: an array of any other length is not
    a viable argument, and neither is a decayed pointer, which is what
    keeps the deduced _N honest
  There is no std::is_structural to ask, so these are the individual
  requirements; section 4 states the conclusion by using the type as an
  NTTP outright.
*/
bool
tests_fixed_string_structural_requirements()
{
    bool ok = true;

    // trivial copies and moves
    D_FS_CHECK(ok,
               std::is_trivially_copy_constructible_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_trivially_move_constructible_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_trivially_copy_assignable_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_trivially_move_assignable_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_trivially_destructible_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_nothrow_destructible_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_trivially_copyable_v<DFixedString<4>>);

    // no polymorphism anywhere
    D_FS_CHECK(ok,
               !std::is_polymorphic_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               !std::has_virtual_destructor_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               !std::is_abstract_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               !std::is_final_v<DFixedString<4>>);

    // trivially copyable, yet not trivial - the user-provided constructor
    // is what separates the two, and it is why there is no way to obtain
    // an uninitialised payload
    D_FS_CHECK(ok,
               !std::is_trivial_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               !std::is_default_constructible_v<DFixedString<4>>);
    D_FS_CHECK(ok,
               !std::is_trivially_default_constructible_v<
                       DFixedString<4>>);

    // ... and why it is not an aggregate: brace-init runs the
    // constructor rather than initialising the array directly
    D_FS_CHECK(ok,
               !std::is_aggregate_v<DFixedString<4>>);

    // the constructor is not explicit, so a literal converts implicitly
    D_FS_CHECK(ok,
               (std::is_convertible_v<const char(&)[4],
                                      DFixedString<4>>));
    D_FS_CHECK(ok,
               (std::is_constructible_v<DFixedString<4>,
                                        const char(&)[4]>));

    // and it binds _N exactly - a mismatched length is not viable, and
    // neither is a pointer that has lost its extent
    D_FS_CHECK(ok,
               !(std::is_constructible_v<DFixedString<4>,
                                         const char(&)[5]>));
    D_FS_CHECK(ok,
               !(std::is_constructible_v<DFixedString<4>,
                                         const char(&)[3]>));
    D_FS_CHECK(ok,
               !(std::is_constructible_v<DFixedString<4>,
                                         const char*>));
    D_FS_CHECK(ok,
               !(std::is_constructible_v<DFixedString<4>, char>));

    return ok;
}

/*
tests_fixed_string_distinctness
  Different lengths are different types.
  Tests the following:
  - DFixedString<N> and DFixedString<M> are unrelated types for N != M,
    with no conversion in either direction
  - two spellings of the same length name the same type
  - the length is recoverable from the type, so nothing about _N is lost
  This matters because _N is the only template argument, and because two
  literals of different length must therefore never collide when used as
  template arguments - a property section 4 leans on.
*/
bool
tests_fixed_string_distinctness()
{
    bool ok = true;

    // distinct lengths, distinct types
    D_FS_CHECK(ok,
               !std::is_same_v<DFixedString<4>, DFixedString<5>>);
    D_FS_CHECK(ok,
               !std::is_same_v<DFixedString<1>, DFixedString<2>>);
    D_FS_CHECK(ok,
               sizeof(DFixedString<4>) != sizeof(DFixedString<5>));

    // ... and with no conversion between them
    D_FS_CHECK(ok,
               !(std::is_convertible_v<DFixedString<4>,
                                       DFixedString<5>>));
    D_FS_CHECK(ok,
               !(std::is_convertible_v<DFixedString<5>,
                                       DFixedString<4>>));
    D_FS_CHECK(ok,
               !(std::is_constructible_v<DFixedString<4>,
                                         DFixedString<5>>));

    // the same length is the same type, however it was reached
    D_FS_CHECK(ok,
               std::is_same_v<DFixedString<4>, DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_same_v<decltype(fs_abc), const DFixedString<4>>);
    D_FS_CHECK(ok,
               std::is_same_v<
                       std::remove_const_t<decltype(fs_abc)>,
                       std::remove_const_t<decltype(fs_embedded)>>);

    // the length survives in the type, and is recoverable from a value
    D_FS_CHECK(ok,
               fs_extent(fs_abc) == 4);
    D_FS_CHECK(ok,
               fs_extent(fs_empty) == 1);
    D_FS_CHECK(ok,
               fs_extent(fs_abc) == sizeof(DFixedString<4>));

    return ok;
}

NS_END  // testing
NS_END  // djinterp
