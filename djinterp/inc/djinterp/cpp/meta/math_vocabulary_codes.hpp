/*******************************************************************************
* djinterp [meta]                                      math_vocabulary_codes.hpp
*
* The values of math_vocabulary.hpp's enums, as #defines: DSign,
* DRelationProperty. Each value is defined and commented here and nowhere else:
* math_vocabulary.hpp's enums take their values from these names. This file
* includes nothing and defines nothing but these names, each ending in _V, so a
* program can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/meta/math_vocabulary_codes.hpp"
*     if (value == D_SIGN_UNKNOWN_V)
*         ...
*   or include math_vocabulary.hpp, which includes this file.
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/meta/math_vocabulary_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DSign
    -----
    1.  D_SIGN_UNKNOWN_V
    2.  D_SIGN_NEGATIVE_V
    3.  D_SIGN_ZERO_V
    4.  D_SIGN_POSITIVE_V
2.  DRelationProperty
    -----------------
    1.  D_RELATION_PROPERTY_NONE_V
    2.  D_RELATION_PROPERTY_REFLEXIVE_V
    3.  D_RELATION_PROPERTY_IRREFLEXIVE_V
    4.  D_RELATION_PROPERTY_SYMMETRIC_V
    5.  D_RELATION_PROPERTY_ANTISYMMETRIC_V
    6.  D_RELATION_PROPERTY_ASYMMETRIC_V
    7.  D_RELATION_PROPERTY_TRANSITIVE_V
    8.  D_RELATION_PROPERTY_CONNEX_V
    9.  D_RELATION_PROPERTY_TRICHOTOMOUS_V
    10. D_RELATION_PROPERTY_SERIAL_V
    11. D_RELATION_PROPERTY_FUNCTIONAL_V
    12. D_RELATION_PROPERTY_INJECTIVE_V
    13. D_RELATION_PROPERTY_DENSE_V
    14. D_RELATION_PROPERTY_EUCLIDEAN_V
*/

#ifndef DJINTERP_META_MATH_VOCABULARY_CODES_HPP
#define DJINTERP_META_MATH_VOCABULARY_CODES_HPP 1


//==============================================================================
// 1.  DSign
//==============================================================================
// DSign's values (math_vocabulary.hpp, 1).

// 1.1
// D_SIGN_UNKNOWN_V
//   value: the sign is not known.
#define D_SIGN_UNKNOWN_V   0

// 1.2
// D_SIGN_NEGATIVE_V
//   value: below zero.
#define D_SIGN_NEGATIVE_V  (-1)

// 1.3
// D_SIGN_ZERO_V
//   value: zero: 1 and not 0, which says unknown.
#define D_SIGN_ZERO_V      1

// 1.4
// D_SIGN_POSITIVE_V
//   value: above zero.
#define D_SIGN_POSITIVE_V  2


//==============================================================================
// 2.  DRelationProperty
//==============================================================================
// DRelationProperty's values (math_vocabulary.hpp, 7).

// 2.1
// D_RELATION_PROPERTY_NONE_V
//   value: no property.
#define D_RELATION_PROPERTY_NONE_V           0

// 2.2
// D_RELATION_PROPERTY_REFLEXIVE_V
//   value: reflexive: for all x, x R x.
#define D_RELATION_PROPERTY_REFLEXIVE_V      (1u << 0)

// 2.3
// D_RELATION_PROPERTY_IRREFLEXIVE_V
//   value: irreflexive: for all x, not x R x.
#define D_RELATION_PROPERTY_IRREFLEXIVE_V    (1u << 1)

// 2.4
// D_RELATION_PROPERTY_SYMMETRIC_V
//   value: symmetric: x R y gives y R x.
#define D_RELATION_PROPERTY_SYMMETRIC_V      (1u << 2)

// 2.5
// D_RELATION_PROPERTY_ANTISYMMETRIC_V
//   value: antisymmetric: x R y and y R x give x == y.
#define D_RELATION_PROPERTY_ANTISYMMETRIC_V  (1u << 3)

// 2.6
// D_RELATION_PROPERTY_ASYMMETRIC_V
//   value: asymmetric: x R y gives not y R x, so irreflexive and
// antisymmetric.
#define D_RELATION_PROPERTY_ASYMMETRIC_V     (1u << 4)

// 2.7
// D_RELATION_PROPERTY_TRANSITIVE_V
//   value: transitive: x R y and y R z give x R z.
#define D_RELATION_PROPERTY_TRANSITIVE_V     (1u << 5)

// 2.8
// D_RELATION_PROPERTY_CONNEX_V
//   value: connex, or total: for all x and y, x R y or y R x.
#define D_RELATION_PROPERTY_CONNEX_V         (1u << 6)

// 2.9
// D_RELATION_PROPERTY_TRICHOTOMOUS_V
//   value: trichotomous: one alone of x R y, y R x and x == y holds.
#define D_RELATION_PROPERTY_TRICHOTOMOUS_V   (1u << 7)

// 2.10
// D_RELATION_PROPERTY_SERIAL_V
//   value: serial: for all x there is a y with x R y.
#define D_RELATION_PROPERTY_SERIAL_V         (1u << 8)

// 2.11
// D_RELATION_PROPERTY_FUNCTIONAL_V
//   value: functional: for all x there is one y at most with x R y.
#define D_RELATION_PROPERTY_FUNCTIONAL_V     (1u << 9)

// 2.12
// D_RELATION_PROPERTY_INJECTIVE_V
//   value: injective: x1 R y and x2 R y give x1 == x2.
#define D_RELATION_PROPERTY_INJECTIVE_V      (1u << 10)

// 2.13
// D_RELATION_PROPERTY_DENSE_V
//   value: dense: x R z and x != z give a y with x R y and y R z.
#define D_RELATION_PROPERTY_DENSE_V          (1u << 11)

// 2.14
// D_RELATION_PROPERTY_EUCLIDEAN_V
//   value: Euclidean: x R y and x R z give y R z.
#define D_RELATION_PROPERTY_EUCLIDEAN_V      (1u << 12)


#endif  // DJINTERP_META_MATH_VOCABULARY_CODES_HPP
