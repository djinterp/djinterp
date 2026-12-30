/*******************************************************************************
* djinterp [text]                                                  xml_tests.cpp
*
*   The module "xml": its entry point, which opens a block per header and a
* test per group, and runs each group or skips it below its header's floor.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/xml_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./xml_tests.hpp"  // corresponding header


/*
d_tests_xml_vocabulary_block
  The block for xml.hpp, C++11 and up.

*/
static
void
d_tests_xml_vocabulary_block(
    dj_test_suite* _suite
)
{
    static const char* const BELOW = "below C++11, xml.hpp's floor";

    (void)d_test_suite_block(_suite,
                             "xml/xml.hpp");

    d_tests_text_run(
        _suite,
        "vocabulary",
        "the shared types and defaults, the enums' values, the encodings' "
        "names, the backend tags and is_xml_backend",
        D_TESTS_TEXT_AT_CPP11(d_tests_xml_vocabulary),
        BELOW);
    d_tests_text_run(
        _suite,
        "accessors",
        "name, value, kind and text, in their short and getter forms, "
        "detected on const members only",
        D_TESTS_TEXT_AT_CPP11(d_tests_xml_accessors),
        BELOW);
    d_tests_text_run(
        _suite,
        "structure",
        "attributes, nodes and elements classified by what they expose; "
        "DXmlNodeClass; the _v forms and the concepts",
        D_TESTS_TEXT_AT_CPP11(d_tests_xml_structure),
        BELOW);
    d_tests_text_run(
        _suite,
        "documents",
        "documents by their root accessor, DXmlDocumentClass, and complete "
        "backends",
        D_TESTS_TEXT_AT_CPP11(d_tests_xml_documents),
        BELOW);

    return;
}

/*
d_tests_xml_dialect_block
  The block for xml_dialect.hpp, C++14 and up.

*/
static
void
d_tests_xml_dialect_block(
    dj_test_suite* _suite
)
{
    static const char* const BELOW = "below C++14, xml_dialect.hpp's floor";

    (void)d_test_suite_block(_suite,
                             "xml/xml_dialect.hpp");

    d_tests_text_run(
        _suite,
        "properties",
        "each dialect's flag, version, namespace and emission rules",
        D_TESTS_TEXT_AT_CPP14(d_tests_xml_dialect_properties),
        BELOW);
    d_tests_text_run(
        _suite,
        "names",
        "valid element and attribute names, at run time and at compile time",
        D_TESTS_TEXT_AT_CPP14(d_tests_xml_dialect_names),
        BELOW);
    d_tests_text_run(
        _suite,
        "detection",
        "is_xml_dialect: the bundled dialects, a custom one, and types that "
        "aren't",
        D_TESTS_TEXT_AT_CPP14(d_tests_xml_dialect_detection),
        BELOW);

    return;
}

/*
d_tests_xml_escape_block
  The block for xml_escape.hpp, C++11 and up.

*/
static
void
d_tests_xml_escape_block(
    dj_test_suite* _suite
)
{
    static const char* const BELOW = "below C++11, xml_escape.hpp's floor";

    (void)d_test_suite_block(_suite,
                             "xml/xml_escape.hpp");

    d_tests_text_run(_suite,
                     "marks",
                     "markup's characters as entities, where each is one",
                     D_TESTS_TEXT_AT_CPP11(d_tests_xml_escape_marks),
                     BELOW);
    d_tests_text_run(
        _suite,
        "space",
        "a carriage return by its number, and in a value a tab and a newline",
        D_TESTS_TEXT_AT_CPP11(d_tests_xml_escape_space),
        BELOW);
    d_tests_text_run(_suite,
                     "missing",
                     "U+FFFD for each character that XML does not have",
                     D_TESTS_TEXT_AT_CPP11(d_tests_xml_escape_missing),
                     BELOW);
    d_tests_text_run(_suite,
                     "utf8",
                     "U+FFFD for bytes that are not UTF-8, one for each run",
                     D_TESTS_TEXT_AT_CPP11(d_tests_xml_escape_utf8),
                     BELOW);

    return;
}

/*
d_tests_xml_tree_block
  The block for xml_template.hpp, C++20 and up.

*/
static
void
d_tests_xml_tree_block(
    dj_test_suite* _suite
)
{
    static const char* const BELOW = "below C++20, xml_template.hpp's floor";

    (void)d_test_suite_block(_suite,
                             "xml/xml_template.hpp");

    d_tests_text_run(_suite,
                     "attributes",
                     "DXmlAttribute: empty, named, compared; make_attribute",
                     D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_attributes),
                     BELOW);
    d_tests_text_run(
        _suite,
        "nodes",
        "children and parents, attributes added, replaced and removed, text, "
        "and the invalid node",
        D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_nodes),
        BELOW);
    d_tests_text_run(
        _suite,
        "documents",
        "the prolog's defaults and setters, the root, make_default_document; "
        "the default backend neither parses nor saves",
        D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_documents),
        BELOW);
    d_tests_text_run(
        _suite,
        "write",
        "the serialised text: prolog, indentation, empty elements, and text "
        "and values escaped",
        D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_write),
        BELOW);
    d_tests_text_run(
        _suite,
        "held",
        "text and values written so that XML can hold them, by the document's "
        "encoding",
        D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_held),
        BELOW);
    d_tests_text_run(
        _suite,
        "path",
        "find_child_by_path: segments, extra slashes, the empty path, and "
        "misses",
        D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_path),
        BELOW);
    d_tests_text_run(_suite,
                     "traits",
                     "the tree's own types meet xml.hpp's protocol",
                     D_TESTS_TEXT_AT_CPP20(d_tests_xml_tree_traits),
                     BELOW);

    return;
}

/*
d_tests_xml_all
  Binds the suite, opens the module, then each header's block and its
tests.

*/
void
d_tests_xml_all(
    dj_test_suite* _suite
)
{
    d_tests_text_bind(_suite);

    (void)d_test_suite_module(_suite,
                              "xml");
    (void)d_test_suite_describe(_suite,
                                "text's XML headers: vocabulary and traits, "
                                "dialects, escapes, and the tree");

    d_tests_xml_vocabulary_block(_suite);
    d_tests_xml_dialect_block(_suite);
    d_tests_xml_escape_block(_suite);
    d_tests_xml_tree_block(_suite);

    d_tests_text_bind(NULL);

    return;
}
