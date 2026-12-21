/*******************************************************************************
* djinterp [core]                                                     drive7.cpp
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/drive7.cpp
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
    rep.title = "Nightly"; rep.author = "teer";
    rep.description = "Regression sweep over <core> & util.";
    DReportModule m; m.name = "meta"; m.description = "type traits";
    DReportUnit u; u.name = "trait_detect"; u.description = "detection idiom";
    u.checks.push_back({"detects member", DTestStatus::passed,
                        "has_member<T>::value", "true", "true"});
    u.checks.push_back({"rejects absent", DTestStatus::failed,
                        "has_member<U>::value", "false", "true"});
    u.checks.push_back({"bare leaf", DTestStatus::skipped, "", "", ""});
    m.units.push_back(u);
    rep.modules.push_back(m);

    DPdfCanvasDocumentRenderer r;

    DCanvasStyle pass_style; pass_style.color = DPdfColor(0.0, 0.55, 0.2);
    DCanvasStyle fail_style; fail_style.color = DPdfColor(0.75, 0.1, 0.1);
    r.register_style("verdict.pass", pass_style);
    r.register_style("verdict.fail", fail_style);

    r.begin_document(DDocAttributes());
    r.heading(1, rep.title, DDocAttributes());
    emit_run_summary(rep, r);
    r.rule(DDocAttributes());
    emit_module_summary(rep.modules[0], r);
    resolve_report_content(rep, content_key_unit(0, 0), r);
    r.end_document();

    const std::string bytes = r.to_bytes();
    std::ofstream("report.pdf", std::ios::binary).write(bytes.data(), bytes.size());
    std::cout << "bytes: " << bytes.size()
              << " | " << bytes.substr(0, 8)
              << " | EOF: " << (bytes.find("%%EOF") != std::string::npos) << "\n";
    return 0;
}
