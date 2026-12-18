/*******************************************************************************
* djinterp [desc]                                              desc_features.hpp
*
*   desc's features in C++: features<L>, a word's grammatical features in
* language L, as narrow as L's word is (two octets for English) and checked at
* compile time against what L has. desc_layout.hpp, which desc_gen makes
* from the data, says which dimensions and values each language has;
* features<lang::english> can be set to a number, a person, a tense or a verb
* form, and setting it to a gender is a compile error, since English's words
* have none. What a value means is the layout's: features<L> is only its
* bits, a value type, copied freely.
*
*   From C++20 the same checks are concepts: language<L> (a type desc has a
* layout for) and has_dimension_v<L, D>, which constrain features<L> and its
* functions so that a misuse is refused where it is named.
*
* HOW TO USE
* ----------
*   features<lang::english> f;
* f.set(dimension::number::pl).set(dimension::person::third);
* f.get<dimension::number>() is dimension::number::pl; f.word() is the engine's
* dj_desc_features (D_CFG_DESC_FEATURE_BITS wide), and
* features<lang::english>(word) reads one back. a.agrees(b) is
* d_desc_features_agree's, all fields at once.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later; concepts from C++20.
*
*
* path:      /inc/djinterp/cpp/desc/desc_features.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.18
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONCEPTS (C++20)
    ----------------
    1.  language, has_dimension_v
2.  FEATURES
    --------
    1.  features
*/

#ifndef DJINTERP_DESC_FEATURES_HPP
#define DJINTERP_DESC_FEATURES_HPP 1

// djinterp
#include "./desc_layout.hpp"  // language_traits, has_dimension, dimension


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  CONCEPTS (C++20)
//==============================================================================

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// 1.1    language, has_dimension_v
//------------------------------------------------------------------------------
// language, has_dimension_v
//   concept and constant: a type desc has a layout for; and whether its
// words say a dimension.
template<typename L>
concept language = requires
{
    typename language_traits<L>::storage;
    language_traits<L>::fields;
};

template<typename L,
         typename D>
inline constexpr bool has_dimension_v = has_dimension<L, D>::value;

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

// D_INTERNAL_DESC_LANGUAGE
//   macro: what a language parameter is: the concept language where C++20
// has concepts, typename before it.
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_INTERNAL_DESC_LANGUAGE language
#else
    #define D_INTERNAL_DESC_LANGUAGE typename
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

// D_INTERNAL_DESC_REQUIRES
//   macro: a requires clause where C++20 has them; nothing before it.
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_INTERNAL_DESC_REQUIRES(_cond) requires (_cond)
#else
    #define D_INTERNAL_DESC_REQUIRES(_cond)
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER


//==============================================================================
// 2.  FEATURES
//==============================================================================

// 2.1    features
//------------------------------------------------------------------------------
// features
//   class: a word's features in a language: its traits' storage, two octets
// for English. Setting or getting a dimension the language does not have is
// a compile error.
template<D_INTERNAL_DESC_LANGUAGE Language>
class features
{
public:
    // traits
    //   type: the language's traits.
    typedef language_traits<Language>  traits;
    // storage
    //   type: the traits' storage: as many octets as the language's word is.
    typedef typename traits::storage   storage;
    // word_type
    //   type: the engine's word of features, dj_desc_features.
    typedef ::dj_desc_features         word_type;

    /**
     * @brief Features that say nothing.
     */
    features() D_NOEXCEPT
        : m_bits(0)
    {}

    /**
     * @brief The engine's word, its bits outside the language's fields dropped.
     *
     * @param[in] _word  the word.
     */
    explicit features(
        word_type _word
    ) D_NOEXCEPT
        : m_bits(static_cast<storage>(_word & traits::fields))
    {}

    /**
     * @brief Sets a dimension to a value (dimension::number::pl); the dimension
     *        is the value's type's, and the language must have it.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    template<typename Value>
        D_INTERNAL_DESC_REQUIRES(
            (has_dimension<Language,
                           typename dimension_of<Value>::type>::value))
    features&
    set(
        Value _value
    ) D_NOEXCEPT
    {
        typedef typename dimension_of<Value>::type dim;

        D_STATIC_ASSERT((has_dimension<Language, dim>::value),
                        "the language's words have no such dimension");

        m_bits = static_cast<storage>(
                     (static_cast<word_type>(m_bits) & ~dim::mask) |
                     ((static_cast<word_type>(_value) << dim::shift) &
                      dim::mask));

        return *this;
    }

    /**
     * @brief A dimension's value; the language must have it.
     *
     * @return the value; none when the features do not say one.
     */
    template<typename Dimension>
        D_INTERNAL_DESC_REQUIRES((has_dimension<Language, Dimension>::value))
    typename Dimension::value
    get() const D_NOEXCEPT
    {
        D_STATIC_ASSERT((has_dimension<Language, Dimension>::value),
                        "the language's words have no such dimension");

        return static_cast<typename Dimension::value>(
                   (static_cast<word_type>(m_bits) & Dimension::mask) >>
                   Dimension::shift);
    }

    /**
     * @brief Whether the features say a value of a dimension the language has.
     *
     * @return true when they say one.
     */
    template<typename Dimension>
        D_INTERNAL_DESC_REQUIRES((has_dimension<Language, Dimension>::value))
    bool
    says() const D_NOEXCEPT
    {
        return (get<Dimension>() != Dimension::none);
    }

    /**
     * @brief Whether the language's words use a value at all (English has
     *        number's sg and pl, not its dual): what set cannot check of a
     *        value known only at run time.
     *
     * @param[in] _value  the value.
     * @return true when they use it.
     */
    template<typename Value>
    static bool
    uses(
        Value _value
    ) D_NOEXCEPT
    {
        typedef typename dimension_of<Value>::type dim;

        return has_dimension<Language, dim>::value &&
                                       traits::uses(
                                           dim::id,
                                           static_cast<unsigned>(_value));
    }

    /**
     * @brief Whether every dimension both say is the same, every field at once
     *        (D_DESC_AGREE).
     *
     * @param[in] _other  the other features.
     * @return true when they agree.
     */
    bool
    agrees(
        const features& _other
    ) const D_NOEXCEPT
    {
        return D_DESC_AGREE(static_cast<word_type>(m_bits),
                            static_cast<word_type>(_other.m_bits),
                            traits::fields,
                            traits::lo,
                            traits::hi);
    }

    /**
     * @brief These features, with the other's where these say nothing.
     *
     * @param[in] _other  the other features.
     * @return the features merged.
     */
    features
    merged(
        const features& _other
    ) const D_NOEXCEPT
    {
        word_type out = m_bits;

        // each dimension this leaves unsaid: the other's
        for (unsigned d = 0; d < D_DESC_DIMENSIONS; ++d)
        {
            const word_type mask = traits::dimension_bits(d);

            // a dimension this does not say
            if ( (mask != 0u) &&
                 ((static_cast<word_type>(m_bits) & mask) == 0u) )
            {
                out |= static_cast<word_type>(_other.m_bits) & mask;
            }
        }

        return features(out);
    }

    /**
     * @brief The engine's word (dj_desc_features).
     *
     * @return the word.
     */
    word_type word() const D_NOEXCEPT
    {
        return m_bits;
    }

    /**
     * @brief Whether two sets of features are the same, bit for bit.
     *
     * @param[in] _other  the other features.
     * @return true when they are.
     */
    bool
    operator==(
        const features& _other
    ) const D_NOEXCEPT
    {
        return (m_bits == _other.m_bits);
    }

    /**
     * @brief Whether two sets of features differ.
     *
     * @param[in] _other  the other features.
     * @return true when they do.
     */
    bool
    operator!=(
        const features& _other
    ) const D_NOEXCEPT
    {
        return (m_bits != _other.m_bits);
    }

private:
    storage m_bits;
};

NS_END  // desc
NS_END  // djinterp

#endif  // DJINTERP_DESC_FEATURES_HPP
