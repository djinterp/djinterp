/*******************************************************************************
* djinterp [desc]                                              desc_language.hpp
*
*   desc's languages in C++: DLanguage, a language as an object whose hooks
* are virtual functions. A language is data first - a dj_desc_language, made
* from res/desc/<tag>/ - and a DLanguage holds a copy of the language it is
* made from, the same tables, with each hook the language has pointing at a C
* function that calls this object's virtual. So the C engine, calling a hook
* as it calls any language's, calls the C++ override, and a language that
* differs from another only where code must - its number words, say - is a
* class of one function: DBritishEnglish (desc_en.hpp) overrides number_write
* and is otherwise English, table for table. A difference a table can hold
* belongs in the data, not here.
*
*   A hook's default is the language's own, so a DLanguage that overrides
* nothing speaks as its language does. An exception a hook throws stops at
* the C boundary: the hook says nothing (no form, no number), and desc's C
* frames never see it.
*
* HOW TO USE
* ----------
*   DEnglish english; DSession session(english); - or derive a class from
* DLanguage (or DEnglish), override a hook, and make a session from it. The
* language must outlive every session and lexicon made from it, which hold its
* dj_desc_language (core()).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_language.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A LANGUAGE
    ----------
    1.  DLanguage
         1.  The hooks
2.  THE C BOUNDARY
    --------------
    1.  Finding the object
    2.  Exceptions
    3.  The hooks
*/

#ifndef DJINTERP_DESC_LANGUAGE_HPP
#define DJINTERP_DESC_LANGUAGE_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "./desc_object.hpp"                  // DObject
#include "../../c/desc/desc_language.h"       // dj_desc_language
#include "../../env/cpp/env_cpp98.h"          // D_ENV_CPP98_HAS_EXCEPTION


NS_DJINTERP
NS_DESC

// forward declarations
class DLanguage;

NS_INTERNAL

    extern "C"
    {
        // the C side of DLanguage's hooks: each finds its object through
        // the language's context and calls its virtual (section 2.3)

        /**
         * @brief DLanguage::inflect, as fn_desc_inflect.
         *
         * @param[in]  _language  the language, made by a DLanguage.
         * @param[in]  _entry     the entry.
         * @param[in]  _form      the form.
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole form has, cut or not; 0 for no such
         *         form.
         */
        inline std::size_t
        d_internal_desc_cpp_inflect(
            const ::dj_desc_language* _language,
            const ::dj_desc_entry*    _entry,
            unsigned                  _form,
            char*                     _out,
            std::size_t               _capacity
        );

        /**
         * @brief DLanguage::lemma, as fn_desc_lemma.
         *
         * @param[in]  _language  the language, made by a DLanguage.
         * @param[in]  _word      the word, as written.
         * @param[in]  _size      its size, in bytes.
         * @param[in]  _category  the category it would be of.
         * @param[in]  _form      the form it would be.
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole lemma has, cut or not; 0 when it cannot
         *         be.
         */
        inline std::size_t
        d_internal_desc_cpp_lemma(
            const ::dj_desc_language* _language,
            const char*               _word,
            std::size_t               _size,
            unsigned                  _category,
            unsigned                  _form,
            char*                     _out,
            std::size_t               _capacity
        );

        /**
         * @brief DLanguage::article, as fn_desc_article.
         *
         * @param[in] _language  the language, made by a DLanguage.
         * @param[in] _word      the word, as written.
         * @param[in] _size      its size, in bytes.
         * @param[in] _flags     its entry's D_DESC_FLAG_AN, _A or _SPELLED; or
         *                       0.
         * @return the article, static.
         */
        inline const char*
        d_internal_desc_cpp_article(
            const ::dj_desc_language* _language,
            const char*               _word,
            std::size_t               _size,
            unsigned                  _flags
        );

        /**
         * @brief DLanguage::number_read, as fn_desc_number_read.
         *
         * @param[in]  _language  the language, made by a DLanguage.
         * @param[in]  _words     the words, each as written, in lower case.
         * @param[in]  _sizes     their sizes, in bytes.
         * @param[in]  _count     how many.
         * @param[out] _out       the number read.
         * @return how many words it took; 0 for none.
         */
        inline std::size_t
        d_internal_desc_cpp_number_read(
            const ::dj_desc_language* _language,
            const char* const*        _words,
            const std::size_t*        _sizes,
            std::size_t               _count,
            ::dj_desc_number*         _out
        );

        /**
         * @brief DLanguage::number_write, as fn_desc_number_write.
         *
         * @param[in]  _language  the language, made by a DLanguage.
         * @param[in]  _value     the number.
         * @param[in]  _flags     the language's own flags.
         * @param[in]  _features  the features it agrees with.
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole text has, cut or not; 0 for a number it
         *         cannot say.
         */
        inline std::size_t
        d_internal_desc_cpp_number_write(
            const ::dj_desc_language* _language,
            const ::dj_desc_number*   _value,
            unsigned                  _flags,
            ::dj_desc_features        _features,
            char*                     _out,
            std::size_t               _capacity
        );
    }

NS_END  // internal


//==============================================================================
// 1.  A LANGUAGE
//==============================================================================

// 1.1    DLanguage
//------------------------------------------------------------------------------
// DLanguage
//   class: a language as an object. Its forms are its language's rules,
// unless a derived class overrides inflect and lemma; its article and its
// numbers are its language's hooks, unless it overrides them. Not copied nor
// moved: the dj_desc_language it holds points at it.
class DLanguage : public DObject
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DLanguage, DObject)

public:
    /**
     * @brief A language object made from a C language: its data, and its hooks
     *        this object's, where the language has them.
     *
     * @param[in] _pack  the language; it must outlive the object.
     */
    explicit
    DLanguage(
        const ::dj_desc_language& _pack
    )
        : m_base(&_pack),
          m_pack(_pack)
    {
        m_pack.context = this;
        m_pack.inflect = &internal::d_internal_desc_cpp_inflect;
        m_pack.lemma   = &internal::d_internal_desc_cpp_lemma;

        // a hook the language has is this object's; one it has not, it has
        // not
        if (_pack.article != D_NULLPTR)
        {
            m_pack.article = &internal::d_internal_desc_cpp_article;
        }

        // a number reader, where the language has one
        if (_pack.number_read != D_NULLPTR)
        {
            m_pack.number_read = &internal::d_internal_desc_cpp_number_read;
        }

        // a number writer, where the language has one
        if (_pack.number_write != D_NULLPTR)
        {
            m_pack.number_write =
                &internal::d_internal_desc_cpp_number_write;
        }
    }

    /**
     * @brief Frees what a derived class holds.
     */
    virtual ~DLanguage()
    {}

    /**
     * @brief The dj_desc_language this object is, which sessions and lexicons
     *        are made from.
     *
     * @return the language, its hooks this object's.
     */
    const ::dj_desc_language& core() const D_NOEXCEPT
    {
        return m_pack;
    }

    /**
     * @brief The language this object was made from.
     *
     * @return the language.
     */
    const ::dj_desc_language& base() const D_NOEXCEPT
    {
        return *m_base;
    }

    /**
     * @brief Its BCP 47 tag.
     *
     * @return the tag: "en", "en-GB".
     */
    std::string tag() const
    {
        return std::string(m_pack.tag);
    }

    /**
     * @brief Its name.
     *
     * @return the name: "English".
     */
    std::string name() const
    {
        return std::string(m_pack.name);
    }

    /**
     * @brief The language in words: its class's name, its tag and its name.
     *
     * @return "DEnglish en (English)".
     */
    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " + tag() + " (" + name() + ")";
    }

    // 1.1.1
    // The hooks
    /**
     * @brief An entry's form that it does not list, as fn_desc_inflect; by
     *        default the language's hook, or its rules (d_desc_inflect).
     *
     * @param[in]  _entry     the entry.
     * @param[in]  _form      the form.
     * @param[out] _out       the buffer; cut to _capacity.
     * @param[in]  _capacity  its size, in bytes.
     * @return the length the whole form has, cut or not; 0 for no such form.
     */
    virtual std::size_t
    inflect(
        const ::dj_desc_entry& _entry,
        unsigned               _form,
        char*                  _out,
        std::size_t            _capacity
    ) const
    {
        return ::d_desc_inflect(m_base,
                                &_entry,
                                _form,
                                _out,
                                _capacity);
    }

    /**
     * @brief The lemma a form no lexicon has would come from, as fn_desc_lemma;
     *        by default the language's hook, or its rules (d_desc_lemma).
     *
     * @param[in]  _word      the word, as written.
     * @param[in]  _size      its size, in bytes.
     * @param[in]  _category  the category it would be of.
     * @param[in]  _form      the form it would be.
     * @param[out] _out       the buffer; cut to _capacity.
     * @param[in]  _capacity  its size, in bytes.
     * @return the length the whole lemma has, cut or not; 0 when it cannot be.
     */
    virtual std::size_t
    lemma(
        const char* _word,
        std::size_t _size,
        unsigned    _category,
        unsigned    _form,
        char*       _out,
        std::size_t _capacity
    ) const
    {
        return ::d_desc_lemma(m_base,
                              _word,
                              _size,
                              _category,
                              _form,
                              _out,
                              _capacity);
    }

    /**
     * @brief The indefinite article before a word, as fn_desc_article; by
     *        default the language's. It is called only for a language that has
     *        the hook.
     *
     * @param[in] _word   the word, as written.
     * @param[in] _size   its size, in bytes.
     * @param[in] _flags  its entry's D_DESC_FLAG_AN, _A or _SPELLED; or 0.
     * @return the article, static.
     */
    virtual const char*
    article(
        const char* _word,
        std::size_t _size,
        unsigned    _flags
    ) const
    {
        return m_base->article(m_base,
                               _word,
                               _size,
                               _flags);
    }

    /**
     * @brief A number in words, read, as fn_desc_number_read; by default the
     *        language's. It is called only for a language that has the hook.
     *
     * @param[in]  _words  the words, each as written, in lower case.
     * @param[in]  _sizes  their sizes, in bytes.
     * @param[in]  _count  how many.
     * @param[out] _out    the number read.
     * @return how many words it took; 0 for none.
     */
    virtual std::size_t
    number_read(
        const char* const* _words,
        const std::size_t* _sizes,
        std::size_t        _count,
        ::dj_desc_number&  _out
    ) const
    {
        return m_base->number_read(m_base,
                                   _words,
                                   _sizes,
                                   _count,
                                   &_out);
    }

    /**
     * @brief A number in words, written, as fn_desc_number_write; by default
     *        the language's. It is called only for a language that has the
     *        hook.
     *
     * @param[in]  _value     the number.
     * @param[in]  _flags     the language's own flags.
     * @param[in]  _features  the features it agrees with.
     * @param[out] _out       the buffer; cut to _capacity.
     * @param[in]  _capacity  its size, in bytes.
     * @return the length the whole text has, cut or not; 0 for a number it
     *         cannot say.
     */
    virtual std::size_t
    number_write(
        const ::dj_desc_number& _value,
        unsigned                _flags,
        ::dj_desc_features      _features,
        char*                   _out,
        std::size_t             _capacity
    ) const
    {
        return m_base->number_write(m_base,
                                    &_value,
                                    _flags,
                                    _features,
                                    _out,
                                    _capacity);
    }

protected:
    /**
     * @brief Names a variety of its language ("en-GB", "British English"),
     *        whose data is the language's.
     *
     * @param[in] _tag   the tag; it must last as long as the object.
     * @param[in] _name  the name; it must last as long as the object.
     */
    void
    retag(
        const char* _tag,
        const char* _name
    ) D_NOEXCEPT
    {
        m_pack.tag  = _tag;
        m_pack.name = _name;
    }

private:
    const ::dj_desc_language*   m_base;
    ::dj_desc_language          m_pack;
};


//==============================================================================
// 2.  THE C BOUNDARY
//==============================================================================

// 2.1    Finding the object
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief The object a language made by a DLanguage belongs to.
     *
     * @param[in] _pack  the language.
     * @pre    _pack was made by a DLanguage, its context.
     * @return the DLanguage.
     */
    inline const DLanguage*
    d_internal_desc_cpp_language(
        const ::dj_desc_language* _pack
    )
    {
        return static_cast<const DLanguage*>(_pack->context);
    }

    /**
     * @brief A writer's answer when its hook threw: nothing written.
     *
     * @param[out] _out       the buffer; "" in it, when it has room.
     * @param[in]  _capacity  its size, in bytes.
     * @return 0.
     */
    inline std::size_t
    d_internal_desc_cpp_nothing(
        char*       _out,
        std::size_t _capacity
    )
    {
        // an empty text, where there is room
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0u;
    }

NS_END  // internal

// 2.2    Exceptions
//------------------------------------------------------------------------------
// D_INTERNAL_DESC_CPP_TRY
//   macro: opens a hook's body where exceptions are on: a try block.
#if D_ENV_CPP98_HAS_EXCEPTION
    #define D_INTERNAL_DESC_CPP_TRY try {
#else
    #define D_INTERNAL_DESC_CPP_TRY
#endif  // D_ENV_CPP98_HAS_EXCEPTION

// D_INTERNAL_DESC_CPP_CATCH
//   macro: closes it: anything thrown is caught, and _x answers instead.
#if D_ENV_CPP98_HAS_EXCEPTION
    #define D_INTERNAL_DESC_CPP_CATCH(_x) } catch (...) { _x; }
#else
    #define D_INTERNAL_DESC_CPP_CATCH(_x)
#endif  // D_ENV_CPP98_HAS_EXCEPTION

// 2.3    The hooks
//------------------------------------------------------------------------------
NS_INTERNAL

    extern "C"
    {
        inline std::size_t
        d_internal_desc_cpp_inflect(
            const ::dj_desc_language* _language,
            const ::dj_desc_entry*    _entry,
            unsigned                  _form,
            char*                     _out,
            std::size_t               _capacity
        )
        {
            D_INTERNAL_DESC_CPP_TRY
            return d_internal_desc_cpp_language(_language)->inflect(*_entry,
                                                                    _form,
                                                                    _out,
                                                                    _capacity);
            D_INTERNAL_DESC_CPP_CATCH(return d_internal_desc_cpp_nothing(
                                                 _out,
                                                 _capacity))
        }

        inline std::size_t
        d_internal_desc_cpp_lemma(
            const ::dj_desc_language* _language,
            const char*               _word,
            std::size_t               _size,
            unsigned                  _category,
            unsigned                  _form,
            char*                     _out,
            std::size_t               _capacity
        )
        {
            D_INTERNAL_DESC_CPP_TRY
            return d_internal_desc_cpp_language(_language)->lemma(_word,
                                                                  _size,
                                                                  _category,
                                                                  _form,
                                                                  _out,
                                                                  _capacity);
            D_INTERNAL_DESC_CPP_CATCH(return d_internal_desc_cpp_nothing(
                                                 _out,
                                                 _capacity))
        }

        inline const char*
        d_internal_desc_cpp_article(
            const ::dj_desc_language* _language,
            const char*               _word,
            std::size_t               _size,
            unsigned                  _flags
        )
        {
            D_INTERNAL_DESC_CPP_TRY
            return d_internal_desc_cpp_language(_language)->article(_word,
                                                                    _size,
                                                                    _flags);
            D_INTERNAL_DESC_CPP_CATCH(return "")
        }

        inline std::size_t
        d_internal_desc_cpp_number_read(
            const ::dj_desc_language* _language,
            const char* const*        _words,
            const std::size_t*        _sizes,
            std::size_t               _count,
            ::dj_desc_number*         _out
        )
        {
            D_INTERNAL_DESC_CPP_TRY
            return d_internal_desc_cpp_language(_language)->number_read(_words,
                                                                        _sizes,
                                                                        _count,
                                                                        *_out);
            D_INTERNAL_DESC_CPP_CATCH(return 0u)
        }

        inline std::size_t
        d_internal_desc_cpp_number_write(
            const ::dj_desc_language* _language,
            const ::dj_desc_number*   _value,
            unsigned                  _flags,
            ::dj_desc_features        _features,
            char*                     _out,
            std::size_t               _capacity
        )
        {
            D_INTERNAL_DESC_CPP_TRY
            return d_internal_desc_cpp_language(_language)->number_write(
                       *_value,
                       _flags,
                       _features,
                       _out,
                       _capacity);
            D_INTERNAL_DESC_CPP_CATCH(return d_internal_desc_cpp_nothing(
                                                 _out,
                                                 _capacity))
        }
    }

    #undef D_INTERNAL_DESC_CPP_TRY
    #undef D_INTERNAL_DESC_CPP_CATCH

NS_END  // internal

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_LANGUAGE_HPP
