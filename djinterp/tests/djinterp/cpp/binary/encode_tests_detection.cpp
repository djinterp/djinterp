/*******************************************************************************
* djinterp [binary]                                   encode_tests_detection.cpp
*
* The encode.hpp suite's tests of the byte-sink probe and the member-encoder
* probe (sections 2 and 3).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/encode_tests_detection.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "encode_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_encode_has_push_back_byte
  the sink probe recognises exactly a push_back(byte) surface
  Tests the following:
  - has_push_back_byte is true for the default DByteString sink
  - it is true for a minimal user sink exposing only push_back(byte)
  - it is false for a type with no push_back at all
  - it is false for a fundamental type (int) that cannot be a sink
  - the has_push_back_byte_v companion mirrors the trait's value
*/
bool tests_encode_has_push_back_byte()
{
    // positive: the default medium and a minimal hand-rolled sink
    D_EN_CHECK(has_push_back_byte<DByteString>::value);
    D_EN_CHECK(has_push_back_byte<DRecordingSink>::value);

    // negative: a struct without push_back, and a fundamental type
    D_EN_CHECK(!has_push_back_byte<DNotASink>::value);
    D_EN_CHECK(!has_push_back_byte<int>::value);

    // the _v companion tracks the trait
    D_EN_CHECK(has_push_back_byte_v<DByteString> ==
               has_push_back_byte<DByteString>::value);
    D_EN_CHECK(has_push_back_byte_v<DRecordingSink> == true);
    D_EN_CHECK(has_push_back_byte_v<DNotASink> == false);

    return true;
}

/*
tests_encode_has_member_encode_into
  the member-encoder probe recognises exactly a member encode_into(sink)
  Tests the following:
  - has_member_encode_into is true for a leaf carrying encode_into, per sink
  - it holds for both the default DByteString sink and a minimal sink
  - it is false for a plain aggregate with no such member
  - it is false for a fundamental type (int)
  - the probe inspects a const object (a const value can still encode itself)
*/
bool tests_encode_has_member_encode_into()
{
    // positive: the custom leaf writes itself into either sink type
    D_EN_CHECK((has_member_encode_into<DEncCustomLeaf, DByteString>::value));
    D_EN_CHECK((has_member_encode_into<DEncCustomLeaf, DRecordingSink>::value));

    // negative: a plain aggregate and a fundamental type have no member surface
    D_EN_CHECK((!has_member_encode_into<DEncPlain, DByteString>::value));
    D_EN_CHECK((!has_member_encode_into<int, DByteString>::value));

    // the probe strips to a const object; a const-qualified argument still
    // matches
    D_EN_CHECK(
        (has_member_encode_into<const DEncCustomLeaf, DByteString>::value));

    return true;
}

NS_END  // testing
NS_END  // djinterp
