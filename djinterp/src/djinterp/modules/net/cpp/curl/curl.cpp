/*******************************************************************************
* djinterp [net]                                                        curl.cpp
*
* djinterp curl - C++ face implementation.
*   The two members of DCaughtException that throw, which the guides keep out
* of headers: keep, which names the exception being handled by throwing it
* again inside its own try, and rethrow, which throws what was kept once
* libcurl is off the stack. From C++11 they carry the very exception; below,
* its nearest standard kind. Empty without exceptions, where the class does
* not exist.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/net/cpp/curl/curl.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.05
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/cpp/curl/curl.hpp"  // corresponding header
// std
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #include <exception>  // std::current_exception, std::rethrow_exception
    #else
        #include <exception>  // std::exception
        #include <new>        // std::bad_alloc
        #include <stdexcept>  // std::runtime_error
    #endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#endif  // D_ENV_CPP98_HAS_EXCEPTION

// only with exceptions: without them the class does not exist
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)


NS_DJINTERP
NS_NET
D_NAMESPACE(D_KEYWORD_CURL)
NS_INTERNAL

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
DCaughtException::keep
  Holds the exception being handled, the very one, through
std::current_exception.
*/
void
DCaughtException::keep() D_NOEXCEPT
{
    m_error = std::current_exception();

    return;
}

/*
DCaughtException::rethrow
  Throws the kept exception again through std::rethrow_exception; with none
kept, returns.
*/
void
DCaughtException::rethrow() const
{
    // only a kept exception is thrown
    if (m_error)
    {
        std::rethrow_exception(m_error);
    }

    return;
}

#else

/*
DCaughtException::keep
  C++98 cannot carry the exception past libcurl's C frames, so keep names it
by throwing it again inside its own try, and keeps its nearest standard kind:
std::bad_alloc as itself, any other std::exception as its what(), anything
else as the fact.
*/
void
DCaughtException::keep() D_NOEXCEPT
{
    try
    {
        throw;
    }
    catch (const std::bad_alloc&)
    {
        m_kind = out_of_memory;
    }
    catch (const std::exception& _error)
    {
        m_kind = standard;
        m_what = _error.what();
    }
    catch (...)
    {
        m_kind = other;
    }

    return;
}

/*
DCaughtException::rethrow
  Throws what keep classified: std::bad_alloc, or a std::runtime_error with
the kept what(), or one saying the exception was not a std::exception. With
nothing kept, returns.
*/
void
DCaughtException::rethrow() const
{
    // each kind keep recorded throws as its own standard exception
    switch (m_kind)
    {
        case out_of_memory:
            throw std::bad_alloc();

        case standard:
            throw std::runtime_error(m_what);

        case other:
            throw std::runtime_error("djinterp::net::curl: a sink threw an "
                                     "exception that is not a "
                                     "std::exception");

        case none:
        default:
            break;
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // internal
NS_END  // curl
NS_END  // net
NS_END  // djinterp


#endif  // D_ENV_CPP98_HAS_EXCEPTION
