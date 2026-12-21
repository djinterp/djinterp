/*******************************************************************************
* djinterp [binary]                                      decode_tests_result.cpp
*
* The decode.hpp suite's tests of DDecodeResult, decode_success and
* decode_failure, and of the member-decode probe (sections 3 and 4).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/decode_tests_result.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "decode_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_decode_result_type
  DDecodeResult is the partial outcome - an ok flag beside a value
  Tests the following:
  - it is an aggregate: brace-initialisation fills ok then value
  - a true result carries the supplied value
  - a false result may still carry a (default) value slot
  - the element type is preserved (DDecodeResult<double> holds a double)
*/
bool tests_decode_result_type()
{
    DDecodeResult<int> _ok{ true, 42 };
    D_DE_CHECK(_ok.m_ok);
    D_DE_CHECK(_ok.m_value == 42);

    DDecodeResult<int> _no{ false, 0 };
    D_DE_CHECK(!_no.m_ok);
    D_DE_CHECK(_no.m_value == 0);

    DDecodeResult<double> _d{ true, 0.5 };
    D_DE_CHECK(_d.m_ok);
    D_DE_CHECK(_d.m_value == 0.5);

    return true;
}

/*
tests_decode_success_failure
  decode_success / decode_failure build the two outcomes
  Tests the following:
  - decode_success yields ok = true carrying the value
  - decode_success strips cv/ref from the deduced element type (an lvalue in
    yields a value-typed result)
  - decode_success moves a movable custom value into place
  - decode_failure yields ok = false with a default-constructed value
*/
bool tests_decode_success_failure()
{
    // basic success
    DDecodeResult<int> _s = decode_success(7);
    D_DE_CHECK(_s.m_ok);
    D_DE_CHECK(_s.m_value == 7);

    // an lvalue argument still deduces a value-typed result (clean_t strip)
    int _lv = 99;
    DDecodeResult<int> _s2 = decode_success(_lv);
    D_DE_CHECK(_s2.m_ok);
    D_DE_CHECK(_s2.m_value == 99);

    // a movable custom value carried through
    DDecodeResult<DRtLeaf> _sc = decode_success(DRtLeaf(0xABCDEF01u));
    D_DE_CHECK(_sc.m_ok);
    D_DE_CHECK(_sc.m_value.m_payload == 0xABCDEF01u);

    // failure carries a default-constructed value
    DDecodeResult<int> _f = decode_failure<int>();
    D_DE_CHECK(!_f.m_ok);
    D_DE_CHECK(_f.m_value == 0);

    DDecodeResult<DRtLeaf> _fc = decode_failure<DRtLeaf>();
    D_DE_CHECK(!_fc.m_ok);
    D_DE_CHECK(_fc.m_value.m_payload == 0u);

    return true;
}

/*
tests_decode_has_member_decode
  the member-decode probe recognises exactly a correctly-typed static decode
  Tests the following:
  - it is true for a leaf whose static decode returns DDecodeResult<itself>
  - it is false for a type with no decode member at all
  - it is false for a type whose decode returns the WRONG type (the return-type
    check, not merely the name check)
  - it is false for a fundamental type
*/
bool tests_decode_has_member_decode()
{
    D_DE_CHECK(has_member_decode<DRtLeaf>::value);

    D_DE_CHECK(!has_member_decode<DDecNoDecode>::value);
    D_DE_CHECK(!has_member_decode<DDecWrongDecode>::value);
    D_DE_CHECK(!has_member_decode<int>::value);

    return true;
}

NS_END  // testing
NS_END  // djinterp
