/*******************************************************************************
* djinterp [core]                                                    drive10.cpp
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/drive10.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <fstream>
#include <iostream>
// djinterp
#include "djinterp/cpp/util/pdf/pdf_canvas_document_renderer.hpp"
#include "djinterp/cpp/util/document/templates/document_dialect.hpp"
#include "djinterp/modules/test/cpp/output/test_report_document.hpp"


using namespace djinterp;
using namespace djinterp::test;

static
DTestReport make_report()
{
    DTestReport rep;
    rep.title = "Nightly Regression"; rep.subtitle = "build 4412";
    rep.author = "teer";
    rep.description = "Sweep over <core> & util.";
    const char* mods[] = { "meta", "container" };
    for (int mi = 0; mi < 2; ++mi)
    {
        DReportModule m; m.name = mods[mi]; m.description = "subsystem";
        for (int ui = 0; ui < 2; ++ui)
        {
            DReportUnit u;
            u.name = std::string(mods[mi]) + "_unit_" + std::to_string(ui);
            u.description = "detection idiom";
            DTestStatus st[] = { DTestStatus::passed, DTestStatus::failed,
                                 DTestStatus::skipped };
            for (int i = 0; i < 3; ++i)
                u.checks.push_back({"c", st[i],
                                    std::string("check_") + std::to_string(i),
                                    "true", (i==1?"false":"true")});
            m.units.push_back(u);
        }
        rep.modules.push_back(m);
    }
    return rep;
}

int main()
{
    const DTestReport rep = make_report();
    DReportDocumentOptions opts;
    opts.page_break_per_module = true;

    // --- PDF, canvas-backed -------------------------------------------------
    DPdfCanvasDocumentRenderer pr;
    DCanvasStyle pass; pass.color = DPdfColor(0.0, 0.5, 0.15);
    DCanvasStyle fail; fail.color = DPdfColor(0.8, 0.05, 0.05);
    DCanvasStyle skip; skip.color = DPdfColor(0.45, 0.45, 0.45);
    pass.align = fail.align = skip.align = DPdfTextAlign::center;
    pr.register_style("verdict.pass", pass);
    pr.register_style("verdict.fail", fail);
    pr.register_style("verdict.skip", skip);
    pr.set_zebra(DPdfColor::from_rgb255(244, 245, 248));

    pr.begin_document(DDocAttributes());
    render_report_document(rep, pr, opts);
    pr.end_document();
    const std::string pdf = pr.to_bytes();
    std::ofstream("full.pdf", std::ios::binary).write(pdf.data(), pdf.size());

    // --- the same composition, other dialects -------------------------------
    for (DDocumentFormat f : { DDocumentFormat::html, DDocumentFormat::text })
    {
        DDocumentDialect d = make_document_dialect(f);
        d.renderer().begin_document(DDocAttributes());
        render_report_document(rep, d.renderer(), opts);
        d.renderer().end_document();
        std::ofstream(std::string("full.") + format_name(f)) << d.str();
        std::cout << format_name(f) << ": " << d.str().size() << " bytes\n";
    }
    std::cout << "pdf: " << pdf.size() << " bytes\n";
    return 0;
}
