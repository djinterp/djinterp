/* contracts.hpp: the contract rules and the assertion's message, read as C++ */

template<typename Type>
class d_holder
{
public:
    /**
     * @brief Negative: a constructor returns nothing to describe.
     *
     * @param[in] _value  the value held.
     */
    explicit
    d_holder(
        const Type& _value
    );
    /**
     * @brief Negative: nor does a destructor.
     */
    ~d_holder();
    /**
     * @brief Positive: a value is returned and never described.
     *
     * @param[in] _other  the holder compared with.
     */
    bool same(
        const d_holder<Type>& _other
    ) const;
    /**
     * @brief Negative: a result is a value, whatever it holds.
     *
     * @return the outcome.
     */
    result<void> run();
    /**
     * @brief Positive: a void function that describes a return.
     *
     * @return none.
     */
    void reset();
    /**
     * @brief Positive: `_second` has no @param, and the comma in the first
     *        parameter's type ends no parameter.
     *
     * @param[in] _first  the pair.
     */
    void take(
        const std::pair<int, Type>& _first,
        int                         _second
    );

    D_STATIC_ASSERT(sizeof(Type) > 0, "Type is complete");
    D_STATIC_ASSERT(sizeof(Type) > 0);

private:
    Type m_value;
};

/**
 * @brief Negative: a constructor defined outside its class.
 *
 * @param[in] _value  the value held.
 */
template<typename Type>
d_holder<Type>::
d_holder(
    const Type& _value
)
    : m_value(_value)
{}

// d_tagged
//   class: heads written through macros, tag and array parameters, and a
//   void result spelled through a trait.
template<typename Type>
class d_tagged
{
public:
    /**
     * @brief Negative: a constructor after a macro of its own.
     *
     * @param[in] _value  the value held.
     */
    D_CONSTEXPR explicit
    d_tagged(
        const Type& _value
    );
    /**
     * @brief Negative: a reference to an array is named inside its
     *        parentheses.  Positive: a tag alone is a type with no name, and
     *        not a name that lacks its underscore.
     *
     * @param[in] _values  the values.
     */
    template<std::size_t Size>
    explicit
    d_tagged(
        const Type (&_values)[Size],
        std::true_type
    );
    /**
     * @brief Negative: a name in parentheses is still the function's.
     *
     * @return the least value.
     */
    static Type (min)();
    /**
     * @brief Negative: void through enable_if.
     *
     * @param[in] _value  the value put.
     */
    template<typename Other>
    typename std::enable_if<(sizeof(Other) > 1)>::type
    put(
        const Other& _value
    );
    /**
     * @brief Positive: enable_if with a type gives a value.
     *
     * @param[in] _value  the value scaled.
     */
    template<typename Other>
    typename std::enable_if<(sizeof(Other) > 1), Other>::type
    scale(
        const Other& _value
    );
};

/**
 * @brief Negative: a macro's call before the type of a function.
 *
 * @param[in] _format  the format.
 * @return the count written.
 */
D_TAGGED_API
D_FORMAT_PRINTF(1, 2)
int
d_tagged_print(
    const char* _format,
    ...
);
