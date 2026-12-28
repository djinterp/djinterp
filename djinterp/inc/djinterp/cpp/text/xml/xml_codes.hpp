/*******************************************************************************
* djinterp [text]                                                  xml_codes.hpp
*
* The values of xml.hpp's enum, as #defines: DXmlNodeKind. Each value is defined
* and commented here and nowhere else: xml.hpp's enum takes its values from
* these names. This file includes nothing and defines nothing but these names,
* each ending in _V, so a program can take every value without the module, and
* any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/xml/xml_codes.hpp"
*
*     if (kind == D_XML_NODE_KIND_ATTRIBUTE_V)
*     {
*         ...
*     }
*
*   or include xml.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/text/xml/xml_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DXmlNodeKind
    ------------
    1.  D_XML_NODE_KIND_ELEMENT_V
    2.  D_XML_NODE_KIND_ATTRIBUTE_V
    3.  D_XML_NODE_KIND_TEXT_V
    4.  D_XML_NODE_KIND_CDATA_SECTION_V
    5.  D_XML_NODE_KIND_ENTITY_REFERENCE_V
    6.  D_XML_NODE_KIND_PROCESSING_INSTRUCTION_V
    7.  D_XML_NODE_KIND_COMMENT_V
    8.  D_XML_NODE_KIND_DOCUMENT_V
    9.  D_XML_NODE_KIND_DOCUMENT_TYPE_V
    10. D_XML_NODE_KIND_DOCUMENT_FRAGMENT_V
    11. D_XML_NODE_KIND_NOTATION_V
    12. D_XML_NODE_KIND_UNKNOWN_V
*/

#ifndef DJINTERP_TEXT_XML_CODES_HPP
#define DJINTERP_TEXT_XML_CODES_HPP 1


//==============================================================================
// 1.  DXmlNodeKind
//==============================================================================
// DXmlNodeKind's values (xml.hpp, 2). The DOM's Node.nodeType constants (DOM
// Standard, 4.4), but 6, ENTITY_NODE, which XML libraries do not agree on; 0 is
// the layer's own.

// 1.1
// D_XML_NODE_KIND_ELEMENT_V
//   value: ELEMENT_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_ELEMENT_V                 1

// 1.2
// D_XML_NODE_KIND_ATTRIBUTE_V
//   value: ATTRIBUTE_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_ATTRIBUTE_V               2

// 1.3
// D_XML_NODE_KIND_TEXT_V
//   value: TEXT_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_TEXT_V                    3

// 1.4
// D_XML_NODE_KIND_CDATA_SECTION_V
//   value: CDATA_SECTION_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_CDATA_SECTION_V           4

// 1.5
// D_XML_NODE_KIND_ENTITY_REFERENCE_V
//   value: ENTITY_REFERENCE_NODE, a legacy value (DOM Standard, 4.4).
#define D_XML_NODE_KIND_ENTITY_REFERENCE_V        5

// 1.6
// D_XML_NODE_KIND_PROCESSING_INSTRUCTION_V
//   value: PROCESSING_INSTRUCTION_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_PROCESSING_INSTRUCTION_V  7

// 1.7
// D_XML_NODE_KIND_COMMENT_V
//   value: COMMENT_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_COMMENT_V                 8

// 1.8
// D_XML_NODE_KIND_DOCUMENT_V
//   value: DOCUMENT_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_DOCUMENT_V                9

// 1.9
// D_XML_NODE_KIND_DOCUMENT_TYPE_V
//   value: DOCUMENT_TYPE_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_DOCUMENT_TYPE_V           10

// 1.10
// D_XML_NODE_KIND_DOCUMENT_FRAGMENT_V
//   value: DOCUMENT_FRAGMENT_NODE (DOM Standard, 4.4).
#define D_XML_NODE_KIND_DOCUMENT_FRAGMENT_V       11

// 1.11
// D_XML_NODE_KIND_NOTATION_V
//   value: NOTATION_NODE, a legacy value (DOM Standard, 4.4).
#define D_XML_NODE_KIND_NOTATION_V                12

// 1.12
// D_XML_NODE_KIND_UNKNOWN_V
//   value: the layer's own: a node of no kind the DOM names.
#define D_XML_NODE_KIND_UNKNOWN_V                 0


#endif  // DJINTERP_TEXT_XML_CODES_HPP
