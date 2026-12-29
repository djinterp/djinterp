/*******************************************************************************
* djinterp [parse]                                        clang_tests_runner.cpp
*
*   The runner for the suite of the front ends that read through libclang: it
* selects the spec face of the suite header and hands clang_spec() to DTest's
* run_module, whose exit code is main's. The section units, which define the
* tests, include the same header without DTEST_SPEC_MODE. Below C++17, and with
* D_CFG_PARSE_LIBCLANG at 0, where the suite is empty, it runs nothing and
* succeeds.
*
*
* requires:  C++17 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/clang/clang_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "../../../../../../../../../tests/djinterp/modules/parse/cpp/clang/clang_tests.hpp"  // clang_spec


// CL_ADDRESS_SANITIZER
//   constant: defined where the address sanitizer, and with it the leak one,
// looks the program over.
#if defined(__SANITIZE_ADDRESS__)
#   define CL_ADDRESS_SANITIZER 1
#elif defined(__has_feature)
#   if __has_feature(address_sanitizer)
#       define CL_ADDRESS_SANITIZER 1
#   endif
#endif

#if defined(CL_ADDRESS_SANITIZER)
/**
 * @brief The leaks that the leak sanitizer lets be: what it calls as it starts.
 *
 * @return LLVM's copy of a buffer, which libclang loses where it makes nothing
 *         of the arguments; a leak of the front ends' own, as of a translation
 *         unit or a string, does not go through it.
 */
extern "C"
const char*
__lsan_default_suppressions()
{
    return "leak:getMemBufferCopy\n";
}
#endif  // CL_ADDRESS_SANITIZER

/**
 * @brief Runs the suite of the front ends that read through libclang.
 *
 * @return 0 when every test passes or is skipped, as run_module reports.
 */
int
main()
{
#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet options = dt::default_test_options();

    return dt::run_module(tt::clang_spec(),
                          "parse.clang unit tests",
                          "The front ends that read C and C++ through "
                          "libclang.",
                          options);
#else
    return 0;
#endif
}
