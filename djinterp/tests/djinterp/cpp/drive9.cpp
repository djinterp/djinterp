/*******************************************************************************
* djinterp [core]                                                     drive9.cpp
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/drive9.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <fstream>
#include <iostream>
// djinterp
#include "djinterp/cpp/util/pdf/pdf_canvas_document_renderer.hpp"
#include "djinterp/modules/test/cpp/output/test_report_content.hpp"


using namespace djinterp;
using namespace djinterp::test;

int main()
{
    DTestReport rep;
    rep.title = "Nightly";
    DReportModule m; m.name = "meta";
    DReportUnit u; u.name = "trait_detect";
    const char* names[] = {"alpha","beta","gamma","delta","epsilon"};
    DTestStatus st[] = { DTestStatus::passed, DTestStatus::failed,
                         DTestStatus::passed, DTestStatus::skipped,
                         DTestStatus::error };
    for (int i = 0; i < 5; ++i)
        u.checks.push_back({names[i], st[i], std::string("check_") + names[i],
                            "true", (i==1?"false":"true")});
    m.units.push_back(u);
    rep.modules.push_back(m);

    DPdfCanvasDocumentRenderer r;

    // the verdict vocabulary emit_unit_table already emits, given colour
    DCanvasStyle pass;  pass.color  = DPdfColor(0.0, 0.50, 0.15);
    DCanvasStyle fail;  fail.color  = DPdfColor(0.80, 0.05, 0.05);
    DCanvasStyle skip;  skip.color  = DPdfColor(0.45, 0.45, 0.45);
    DCanvasStyle err;   err.color   = DPdfColor(0.60, 0.30, 0.00);
    pass.align = fail.align = skip.align = err.align = DPdfTextAlign::center;
    r.register_style("verdict.pass",  pass);
    r.register_style("verdict.fail",  fail);
    r.register_style("verdict.skip",  skip);
    r.register_style("verdict.error", err);
    r.set_zebra(DPdfColor::from_rgb255(244, 245, 248));

    r.begin_document(DDocAttributes());
    r.heading(1, rep.title, DDocAttributes());
    resolve_report_content(rep, content_key_unit(0, 0), r);
    r.end_document();

    const std::string b = r.to_bytes();
    std::ofstream("styled.pdf", std::ios::binary).write(b.data(), b.size());
    std::cout << "bytes: " << b.size() << "\n";
    return 0;
}
