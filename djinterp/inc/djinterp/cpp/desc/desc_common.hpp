/*******************************************************************************
* djinterp [desc]                                                desc_common.hpp
*
*   What every part of desc's C++ face shares: its namespace, the statuses
* desc reports, and the one way a C writer's text becomes a std::string.
*
*   The C++ face of desc is the C core wearing C++ clothes, never a second
* engine. Each class holds the C type it stands for, or a pointer to it, and
* each member forwards to the C function of the same name; there is no second
* algorithm anywhere in it. So what the C core reads, writes and refuses, the
* face reads, writes and refuses, by construction.
*
* HOW TO USE
* ----------
*   Nothing to call here: the other headers include it. A program includes
* desc_session.hpp (sessions, reports, receivers), desc_lexicon.hpp and a
* language's header (desc_en.hpp), and links desc's C units.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   cfg_desc_session.h, through the C headers. C++98 or later: from C++11 the
* owning classes move as well, and receivers and puts take lambdas.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE NAMESPACE
    -------------
    1.  D_KEYWORD_DESC
    2.  NS_DESC
2.  STATUSES
    --------
    1.  DStatus
3.  TEXT
    ----
    1.  whole_text (internal)
*/

#ifndef DJINTERP_DESC_COMMON_HPP
#define DJINTERP_DESC_COMMON_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../djinterp.hpp"                // framework root
#include "../../c/desc/desc_session.h"    // the C core


//==============================================================================
// 1.  THE NAMESPACE
//==============================================================================

// 1.1    D_KEYWORD_DESC
//------------------------------------------------------------------------------
// D_KEYWORD_DESC
//   keyword: resolves to `desc`, for identifiers, macros and namespaces of
// the natural-language subframework. Guarded, so the core may adopt it.
#ifndef D_KEYWORD_DESC
    #define D_KEYWORD_DESC desc
#endif  // D_KEYWORD_DESC

// 1.2    NS_DESC
//------------------------------------------------------------------------------
// NS_DESC
//   namespace: opens the `desc` namespace. Nest it inside NS_DJINTERP and
// close it with NS_END.
#ifndef NS_DESC
    #define NS_DESC D_NAMESPACE(D_KEYWORD_DESC)
#endif  // NS_DESC

NS_DJINTERP
NS_DESC


//==============================================================================
// 2.  STATUSES
//==============================================================================

// 2.1    DStatus
//------------------------------------------------------------------------------
// DStatus
//   struct: what a reading or an offer came to, the C core's D_DESC_*
// codes by name.
struct DStatus
{
    // value
    //   enum: the statuses, each the C core's code of the same name.
    enum value
    {
        ok           = D_DESC_OK,
        no_reading   = D_DESC_NO_READING,
        ambiguous    = D_DESC_AMBIGUOUS,
        refused      = D_DESC_REFUSED,
        not_mine     = D_DESC_NOT_MINE,
        budget       = D_DESC_BUDGET,
        too_long     = D_DESC_TOO_LONG,
        bad_text     = D_DESC_BAD_TEXT,
        no_memory    = D_DESC_NO_MEMORY,
        bad_argument = D_DESC_BAD_ARGUMENT,
        asked        = D_DESC_ASKED
    };

    /**
     * @brief A status's name, as its enumerator spells it.
     *
     * @param[in] _status  the status.
     * @return the name, static; "unknown" for a code that is no status.
     */
    static const char*
    name(
        int _status
    ) D_NOEXCEPT
    {
        static const char* const NAMES[] =
        {
            "ok", "no_reading", "ambiguous", "refused", "not_mine", "budget",
            "too_long", "bad_text", "no_memory", "bad_argument", "asked"
        };

        return ( (_status >= 0) &&
                 (_status < static_cast<int>(sizeof(NAMES) /
                                             sizeof(NAMES[0]))) )
                   ? NAMES[_status] : "unknown";
    }
};


//==============================================================================
// 3.  TEXT
//==============================================================================

// 3.1    whole_text (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief The whole of what one of desc's C writers writes.
     *
     * @param[in] _writer  the writer: given a buffer and its size, it writes
     *                     and returns the length the whole would have.
     * @return the text.
     *
     * It is given a small buffer first, and again one of that length when the
     * first was cut.
     */
    template<typename Writer>
    std::string
    whole_text(
        const Writer& _writer
    )
    {
        char        small[256];  // filled before it is read
        std::size_t length = _writer(small,
                                     sizeof(small));

        // it fit the small buffer: that text
        if (length < sizeof(small))
        {
            return std::string(small,
                               length);
        }

        std::vector<char> large(length + 1u);

        length = _writer(&large[0],
                         large.size());

        return std::string(&large[0],
                           (length < large.size())
                               ? length : large.size() - 1u);
    }

NS_END  // internal

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_COMMON_HPP
