/*******************************************************************************
* djinterp [core]                                                     drive5.cpp
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/drive5.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <iostream>
// djinterp
#include "djinterp/modules/test/cpp/output/test_report_content.hpp"
#include "djinterp/cpp/util/document/templates/document_dialect.hpp"


using namespace djinterp;
using namespace djinterp::test;

int main()
{
    DTestReport rep;
    rep.title = "Nightly"; rep.subtitle = "build 4412"; rep.author = "teer";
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

    for (DDocumentFormat f : { DDocumentFormat::text,
                               DDocumentFormat::markdown,
                               DDocumentFormat::html })
    {
        DDocumentDialect d = make_document_dialect(f);
        d.renderer().begin_document(DDocAttributes());
        emit_run_summary(rep, d.renderer());
        emit_module_summary(rep.modules[0], d.renderer());
        bool bound = resolve_report_content(rep, content_key_unit(0, 0),
                                            d.renderer());
        d.renderer().end_document();
        std::cout << "########## " << format_name(f)
                  << "  (unit key bound: " << (bound ? "yes":"no") << ")\n"
                  << d.str() << "\n";
    }
    std::cout << "unbound key probes false: "
              << (report_binds_content(rep, "unit.9.9") ? "NO" : "yes") << "\n";
    return 0;
}
