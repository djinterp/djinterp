/*******************************************************************************
* djinterp [tools]                                           bitwisedom_main.cpp
*
* bitwisedom: the command line's main.
*   Everything is run_cli's (cli.hpp): the commands that read a sheet, those
* that make or change one, and `gui`, which loads the window's module.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/tools/bitwisedom_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.21
*******************************************************************************/
// bitwisedom
#include "../../../../../inc/djinterp/tools/bitwisedom/cli.hpp"  // run_cli


/**
 * @brief Runs bitwisedom: everything is run_cli's.
 *
 * @param[in]     _argc  the argument count.
 * @param[in,out] _argv  the arguments.
 * @return its exit status.
 *
 * Everything is run_cli's: the arguments go to it, and its exit status is the
 * program's.
 */
int
main(
    int    _argc,
    char** _argv
)
{
    return bitwisedom::run_cli(_argc,
                               _argv);
}
