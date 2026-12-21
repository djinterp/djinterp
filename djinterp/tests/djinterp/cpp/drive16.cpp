/*******************************************************************************
* djinterp [core]                                                    drive16.cpp
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/drive16.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "djinterp/modules/test/cpp/output/test_layout_suite.hpp"
int main()
{
    djinterp::test::DReportBuilder rb;
    djinterp::test::register_layout_tests(rb);
    rb.finish();
    return (rb.failed() == 0) ? 0 : 1;
}
