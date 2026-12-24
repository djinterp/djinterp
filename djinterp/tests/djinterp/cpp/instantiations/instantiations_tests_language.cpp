/*******************************************************************************
* djinterp [instantiations]                    instantiations_tests_language.cpp
*
*   35 class templates of the parse, parsegen and interp modules, each made
* whole for one set of arguments, so that every member of it is compiled, and
* linked, whether or not another suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_language.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/modules/parse/cpp/cli/arg_parser/arg_type.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/diagnostic.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/expression/expression.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/expression/expression_static.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/machine.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/parse.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/parse_context.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/parser/free.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/parser/parser.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/pattern_occurrence.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/pool.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/primitives.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/prism.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/program.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/scanner/scanner.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/selective.hpp"
#include "../../../../inc/djinterp/modules/parse/cpp/token/token.hpp"
#include "../../../../inc/djinterp/modules/parsegen/cpp/analysis.hpp"
#include "../../../../inc/djinterp/modules/parsegen/cpp/grammar.hpp"
#include "../../../../inc/djinterp/modules/parsegen/cpp/registry.hpp"
#include "../../../../inc/djinterp/modules/interp/cpp/spine.hpp"


// djinterp/modules/parse/cpp/cli/arg_parser/arg_type.hpp
template struct djinterp::parse::cli::container_traits<std::vector<int>>;

// djinterp/modules/parse/cpp/diagnostic.hpp
template class djinterp::parse::DFixedDiagnostics<4, 4>;

// djinterp/modules/parse/cpp/expression/expression.hpp
template class djinterp::DAnnotatedExpression<int, int, int>;
template class djinterp::DExprLayer<int, int, int>;
template class djinterp::DOperatorSignature<int>;

// djinterp/modules/parse/cpp/expression/expression_static.hpp
template class djinterp::DStaticLeaf<int>;

// djinterp/modules/parse/cpp/machine.hpp
template class djinterp::parse::DFixedOpSet<4>;

// djinterp/modules/parse/cpp/parse.hpp
template class djinterp::parse::DParseResult<int>;
template struct djinterp::parse::DParseState<int>;

// djinterp/modules/parse/cpp/parse_context.hpp
template class djinterp::parse::DParseContext<>;

// djinterp/modules/parse/cpp/parser/free.hpp
template class djinterp::parse::DFreeApParser<int>;
template class djinterp::parse::DFreeParser<int>;
template class djinterp::parse::DFreeSelParser<int>;

// djinterp/modules/parse/cpp/parser/parser.hpp
template class djinterp::parse::DParser<int>;

// djinterp/modules/parse/cpp/pattern_occurrence.hpp
template struct djinterp::DPositionedMatch<int>;

// djinterp/modules/parse/cpp/pool.hpp
template class djinterp::parse::DFixedPool<4, 4>;

// djinterp/modules/parse/cpp/primitives.hpp
template class djinterp::parse::DAnyParser<>;
template class djinterp::parse::DEofParser<>;
template class djinterp::parse::DFailParser<int>;
template class djinterp::parse::DNoneOfSetParser<>;
template class djinterp::parse::DOneOfSetParser<>;
template class djinterp::parse::DPositionParser<>;
template class djinterp::parse::DRemainingParser<>;
template class djinterp::parse::DSatisfyParser<std::function<int(int)>>;
template class djinterp::parse::DSucceedParser<int>;

// djinterp/modules/parse/cpp/prism.hpp
template class djinterp::parse::DPrism<int>;

// djinterp/modules/parse/cpp/program.hpp
template class djinterp::parse::DFixedProgram<4>;

// djinterp/modules/parse/cpp/scanner/scanner.hpp
template struct djinterp::parse::DScanDiagnostic<int>;

// djinterp/modules/parse/cpp/selective.hpp
template class djinterp::DEither<int, int>;

// djinterp/modules/parse/cpp/token/token.hpp
template struct djinterp::parse::DToken<int, int>;

// djinterp/modules/parsegen/cpp/analysis.hpp
template class djinterp::parsegen::DFixedFacts<4, 4>;

// djinterp/modules/parsegen/cpp/grammar.hpp
template class djinterp::parsegen::DFixedGrammar<4, 4>;

// djinterp/modules/parsegen/cpp/registry.hpp
template class djinterp::parsegen::DFixedRegistry<4>;

// djinterp/modules/interp/cpp/spine.hpp
template class djinterp::interp::DCommandRegistry<int>;
template class djinterp::interp::DCommandSpec<int>;
