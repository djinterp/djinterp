/*******************************************************************************
* djinterp [functional]                               test_functional_parity.cpp
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/functional/test_functional_parity.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
/*
test_functional_parity.cpp
  The differential test required by the parity law:

      canon(lower(A (*)_cpp B))  ==  canon(lower(A) (*)_c B)

  For each formal object implemented on both sides, the same inputs are pushed
through the C++ face and through the C kernel and the results are compared
byte for byte. A mismatch is a parity break; a compile failure on either side
is a worse one.

  What is compared: the algebra (Semigroup, Monoid), the fold, the
transducer stages and their composition, and the quantifiers. The monoid
newtypes and the transducer factories are spelled flat in `djinterp`, where
monoid.hpp and transducer.hpp declare them.

  Built and run by CTest, from the leaf functional/parity, with the C
kernel's sources the comparisons call.
*/

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <cstring>  // std::memcmp
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/functional/accumulator.hpp"  // any_match
#include "../../../../inc/djinterp/cpp/functional/monoid.hpp"  // DSum, DAll
#include "../../../../inc/djinterp/cpp/functional/reduce.hpp"       // reduce_rt
#include "../../../../inc/djinterp/cpp/functional/transducer.hpp"  // transduce_into_vector
#include "../../../../inc/djinterp/c/functional/monoid.h"           // dj_monoid
#include "../../../../inc/djinterp/c/functional/reducer.h"  // d_fold_left
#include "../../../../inc/djinterp/c/functional/transducer.h"  // dj_transducer_stage
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // intmax_t


namespace
{
    // parity_tally
    //   struct: the running count of differential comparisons.
    struct parity_tally
    {
        std::size_t m_compared;
        std::size_t m_agreed;
    };

    // record
    //   function: counts one comparison, and names it where the faces disagree.
    void
    record(
        parity_tally& _tally,
        bool          _agrees,
        const char*   _label
    )
    {
        _tally.m_compared = _tally.m_compared + 1;

        if (_agrees)
        {
            _tally.m_agreed = _tally.m_agreed + 1;
        }
        else
        {
            std::printf("    PARITY BREAK  %s\n",
                        _label);
        }

        return;
    }

    // exact_bits
    //   compares two values of the same width by their object representation,
    // which is what `canon` means for a scalar: no promotion, no tolerance.
    template<typename _Type>
    bool
    exact_bits(
        const _Type& _left,
        const _Type& _right
    )
    {
        return (std::memcmp(&_left,
                            &_right,
                            sizeof(_Type)) == 0);
    }

    /*
    compare_integer_monoid
      Runs one intmax_t monoid through both faces: identity, pairwise combine,
    and the fold over a sequence.
    */
    template<typename _CppNewtype>
    void
    compare_integer_monoid(
        parity_tally&           _tally,
        const struct dj_monoid& _c_monoid,
        const char*             _label
    )
    {
        std::vector<intmax_t>       sample;
        std::vector<_CppNewtype>    lifted;
        intmax_t                    c_identity;  // filled before it is read
        intmax_t                    c_combined;  // filled before it is read
        intmax_t                    c_folded;    // filled before it is read
        char                        name[128];   // filled before it is read

        sample.push_back(3);
        sample.push_back(-7);
        sample.push_back(11);
        sample.push_back(2);

        for (std::size_t i = 0; i < sample.size(); ++i)
        {
            lifted.push_back(_CppNewtype(sample[i]));
        }

        // identity
        intmax_t cpp_identity = djinterp::mempty<_CppNewtype>().m_value;
        d_mempty(&_c_monoid,
                 &c_identity);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mempty",
                      _label);
        record(_tally,
               exact_bits(cpp_identity,
                          c_identity),
               name);

        // pairwise combine
        const _CppNewtype cpp_pair     = djinterp::mappend(
                                             _CppNewtype(sample[0]),
                                             _CppNewtype(sample[1]));
        const intmax_t    cpp_combined = cpp_pair.m_value;

        d_mappend(d_monoid_semigroup(&_c_monoid),
                  &c_combined,
                  &sample[0],
                  &sample[1]);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mappend",
                      _label);
        record(_tally,
               exact_bits(cpp_combined,
                          c_combined),
               name);

        // fold over the whole sequence
        intmax_t cpp_folded = djinterp::mconcat(lifted).m_value;
        d_mconcat(&_c_monoid,
                  sample.data(),
                  sample.size(),
                  &c_folded);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mconcat",
                      _label);
        record(_tally,
               exact_bits(cpp_folded,
                          c_folded),
               name);

        // the empty fold, which is answerable only because of the identity
        cpp_folded = djinterp::mconcat(std::vector<_CppNewtype>()).m_value;
        d_mconcat(&_c_monoid,
                  sample.data(),
                  0,
                  &c_folded);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mconcat over empty",
                      _label);
        record(_tally,
               exact_bits(cpp_folded,
                          c_folded),
               name);

        return;
    }

    /*
    compare_bool_monoid
      Runs one boolean monoid through both faces.
    */
    template<typename _CppNewtype>
    void
    compare_bool_monoid(
        parity_tally&           _tally,
        const struct dj_monoid& _c_monoid,
        const char*             _label
    )
    {
        std::vector<bool>        sample;
        std::vector<_CppNewtype> lifted;
        bool                     c_value;    // filled before it is read
        bool                     c_pair;     // filled before it is read
        bool                     packed[3];  // filled before it is read
        char                     name[128];  // filled before it is read

        sample.push_back(true);
        sample.push_back(false);
        sample.push_back(true);

        for (std::size_t i = 0; i < sample.size(); ++i)
        {
            lifted.push_back(_CppNewtype(sample[i]));
            packed[i] = sample[i];
        }

        bool cpp_value = djinterp::mempty<_CppNewtype>().m_value;
        d_mempty(&_c_monoid,
                 &c_value);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mempty",
                      _label);
        record(_tally,
               (cpp_value == c_value),
               name);

        bool cpp_pair = djinterp::mappend(_CppNewtype(true),
                                          _CppNewtype(false)).m_value;
        {
            bool left  = true;
            bool right = false;
            d_mappend(d_monoid_semigroup(&_c_monoid),
                      &c_pair,
                      &left,
                      &right);
        }
        std::snprintf(name,
                      sizeof(name),
                      "%s: mappend",
                      _label);
        record(_tally,
               (cpp_pair == c_pair),
               name);

        cpp_value = djinterp::mconcat(lifted).m_value;
        d_mconcat(&_c_monoid,
                  packed,
                  3,
                  &c_value);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mconcat",
                      _label);
        record(_tally,
               (cpp_value == c_value),
               name);

        return;
    }

    /*
    compare_double_monoid
      Runs one double monoid through both faces. min and max are exact; sum and
    product are compared exactly here on deliberately exact inputs, because
    floating-point associativity is a stated non-property and a tolerance has
    not yet been fixed in a .tex (open question 4).
    */
    template<typename _CppNewtype>
    void
    compare_double_monoid(
        parity_tally&           _tally,
        const struct dj_monoid& _c_monoid,
        const char*             _label
    )
    {
        std::vector<double>      sample;
        std::vector<_CppNewtype> lifted;
        double                   c_value;    // filled before it is read
        char                     name[128];  // filled before it is read

        // powers of two, so every partial result is exactly representable and
        // the comparison is not secretly testing the rounding mode
        sample.push_back(0.5);
        sample.push_back(-4.0);
        sample.push_back(2.0);
        sample.push_back(8.0);

        for (std::size_t i = 0; i < sample.size(); ++i)
        {
            lifted.push_back(_CppNewtype(sample[i]));
        }

        double cpp_value = djinterp::mempty<_CppNewtype>().m_value;
        d_mempty(&_c_monoid,
                 &c_value);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mempty",
                      _label);
        record(_tally,
               exact_bits(cpp_value,
                          c_value),
               name);

        cpp_value = djinterp::mconcat(lifted).m_value;
        d_mconcat(&_c_monoid,
                  sample.data(),
                  sample.size(),
                  &c_value);
        std::snprintf(name,
                      sizeof(name),
                      "%s: mconcat",
                      _label);
        record(_tally,
               exact_bits(cpp_value,
                          c_value),
               name);

        return;
    }

    // parity_fold_add
    //   function: the C fold step that mirrors the C++ runtime reducer.
    void
    parity_fold_add(
        void*       _accumulator,
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        *(intmax_t*)_accumulator = (*(intmax_t*)_accumulator) +
                                   (*(const intmax_t*)_element);

        return;
    }

    /*
    compare_fold_driver
      Compares the C++ runtime fold driver against the C array driver over the
    same reducer body. This is the step/driver split asserted across languages:
    one reducer body, two implementations of the loop.
    */
    void
    compare_fold_driver(
        parity_tally& _tally
    )
    {
        std::vector<intmax_t> sample;

        sample.push_back(4);
        sample.push_back(-9);
        sample.push_back(15);
        sample.push_back(0);
        sample.push_back(7);

        intmax_t cpp_result = djinterp::reduce_rt([](intmax_t _acc, intmax_t _x)
                                                  {
                                                      return _acc + _x;
                                                  },
                                                  (intmax_t)0,
                                                  sample.begin(),
                                                  sample.end());

        intmax_t c_result = 0;
        d_fold_left(sample.data(),
                    sample.size(),
                    sizeof(intmax_t),
                    &c_result,
                    &parity_fold_add,
                    NULL);

        record(_tally,
               exact_bits(cpp_result,
                          c_result),
               "fold: reduce_rt vs d_fold_left");

        // the empty fold must return the seed unchanged on both sides
        cpp_result = djinterp::reduce_rt([](intmax_t _acc, intmax_t _x)
                                         {
                                             return _acc + _x;
                                         },
                                         (intmax_t)42,
                                         sample.begin(),
                                         sample.begin());

        c_result = 42;
        d_fold_left(sample.data(),
                    0,
                    sizeof(intmax_t),
                    &c_result,
                    &parity_fold_add,
                    NULL);

        record(_tally,
               exact_bits(cpp_result,
                          c_result),
               "fold: empty range returns the seed on both sides");

        return;
    }

    /*
    compare_semigroup_without_identity
      Asserts the stated non-property on both sides: a Semigroup supplies no
    identity, so the C++ face offers no mempty for a bare semigroup and the C
    fold over an empty sequence must fail rather than invent an answer.
    */
    void
    compare_semigroup_without_identity(
        parity_tally& _tally
    )
    {
        intmax_t           sink;  // filled before it is read

        struct dj_semigroup first = d_semigroup_first(sizeof(intmax_t));
        intmax_t sample = 5;

        record(_tally,
               (!d_semigroup_reduce(&first,
                                    &sample,
                                    0,
                                    &sink)),
               "semigroup: empty fold fails, having no identity");

        // and the same object under a monoid DOES answer, via its identity
        {
            struct dj_monoid sum = d_monoid_sum_intmax();
            intmax_t        out = 999;

            record(_tally,
                   ( (d_mconcat(&sum,
                                &sample,
                                0,
                                &out)) &&
                     (out == 0) ),
                   "monoid: empty fold answers mempty");
        }

        return;
    }
}

// C-linkage callbacks, so the C kernel receives function pointers whose
// linkage matches the typedefs it declares.
extern "C"
{
    // parity_pred_even
    //   function: the C face's test for an even intmax_t.
    static
    bool
    parity_pred_even(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return ( ((*(const intmax_t*)_element) % 2) == 0 );
    }

    // parity_pred_below_eight
    //   function: the C face's test for an intmax_t below eight.
    static
    bool
    parity_pred_below_eight(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return ( (*(const intmax_t*)_element) < 8 );
    }

    // parity_pred_positive
    //   function: the C face's test for a positive intmax_t.
    static
    bool
    parity_pred_positive(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return ( (*(const intmax_t*)_element) > 0 );
    }

    // parity_transform_double
    //   function: the C face's doubling of an intmax_t.
    static
    bool
    parity_transform_double(
        const void* _in,
        void*       _out,
        void*       _context
    )
    {
        (void)_context;

        *(intmax_t*)_out = (*(const intmax_t*)_in) * 2;

        return true;
    }
}

namespace
{
    // parity_sample_ten
    //   function: one to ten, the sample that every sequence case starts from.
    std::vector<intmax_t>
    parity_sample_ten()
    {
        std::vector<intmax_t> v;

        for (intmax_t i = 1; i <= 10; ++i)
        {
            v.push_back(i);
        }

        return v;
    }

    // same_sequence
    //   function: whether both faces gave the same elements, in the same order.
    bool
    same_sequence(
        const std::vector<intmax_t>& _cpp,
        const intmax_t*              _c,
        std::size_t                  _c_count
    )
    {
        if (_cpp.size() != _c_count)
        {
            return false;
        }

        if (_c_count == 0)
        {
            return true;
        }

        return (std::memcmp(_cpp.data(),
                            _c,
                            _c_count * sizeof(intmax_t)) == 0);
    }

    /*
    compare_transducer_chains
      Runs the same chains through both faces. The C++ factories are spelled
    flat in `djinterp`, not `djinterp::transducers`, because transducer.hpp
    never opens that namespace.
    */
    void
    compare_transducer_chains(
        parity_tally& _tally
    )
    {
        std::vector<intmax_t>     input;
        std::vector<intmax_t>     cpp_out;
        struct dj_transducer_stage stages[2];  // filled before it is read
        intmax_t                  c_out[32];
        intmax_t                  scratch;  // filled before it is read

        input = parity_sample_ten();

        cpp_out = djinterp::transduce_into_vector<intmax_t>(
                      djinterp::filter([](intmax_t _x)
                                       {
                                           return (_x % 2) == 0;
                                       }),
                      input);
        stages[0] = d_transducer_filter(&parity_pred_even,
                                        NULL);
        std::size_t written = 0;
        d_transduce_into_array(stages,
                               1,
                               input.data(),
                               input.size(),
                               sizeof(intmax_t),
                               c_out,
                               32,
                               &written);
        record(_tally,
               same_sequence(cpp_out,
                             c_out,
                             written),
               "transducer: filter");

        cpp_out = djinterp::transduce_into_vector<intmax_t>(
            djinterp::compose(djinterp::filter([](intmax_t _x)
                                               {
                                                   return (_x % 2) == 0;
                                               }),
                              djinterp::take_transducer(3)),
            input);
        stages[0] = d_transducer_filter(&parity_pred_even,
                                        NULL);
        stages[1] = d_transducer_take(3);
        written   = 0;
        d_transduce_into_array(stages,
                               2,
                               input.data(),
                               input.size(),
                               sizeof(intmax_t),
                               c_out,
                               32,
                               &written);
        record(_tally,
               same_sequence(cpp_out,
                             c_out,
                             written),
               "transducer: filter | take (short-circuit)");

        cpp_out = djinterp::transduce_into_vector<intmax_t>(
                      djinterp::compose(djinterp::map([](intmax_t _x)
                                                      {
                                                          return _x * 2;
                                                      }),
                                        djinterp::filter([](intmax_t _x)
                                                         {
                                                             return _x < 8;
                                                         })),
                      input);
        stages[0] = d_transducer_map(&parity_transform_double,
                                     NULL,
                                     &scratch);
        stages[1] = d_transducer_filter(&parity_pred_below_eight,
                                        NULL);
        written   = 0;
        d_transduce_into_array(stages,
                               2,
                               input.data(),
                               input.size(),
                               sizeof(intmax_t),
                               c_out,
                               32,
                               &written);
        record(_tally,
               same_sequence(cpp_out,
                             c_out,
                             written),
               "transducer: map | filter (stage order)");

        cpp_out = djinterp::transduce_into_vector<intmax_t>(
                      djinterp::drop_transducer(4),
                      input);
        stages[0] = d_transducer_drop(4);
        written   = 0;
        d_transduce_into_array(stages,
                               1,
                               input.data(),
                               input.size(),
                               sizeof(intmax_t),
                               c_out,
                               32,
                               &written);
        record(_tally,
               same_sequence(cpp_out,
                             c_out,
                             written),
               "transducer: drop");

        cpp_out = djinterp::transduce_into_vector<intmax_t>(
                      djinterp::take_transducer(0),
                      input);
        stages[0] = d_transducer_take(0);
        written   = 0;
        d_transduce_into_array(stages,
                               1,
                               input.data(),
                               input.size(),
                               sizeof(intmax_t),
                               c_out,
                               32,
                               &written);
        record(_tally,
               same_sequence(cpp_out,
                             c_out,
                             written),
               "transducer: take(0) emits nothing");

        cpp_out = djinterp::transduce_into_vector<intmax_t>(
                      djinterp::take_transducer(99),
                      input);
        stages[0] = d_transducer_take(99);
        written   = 0;
        d_transduce_into_array(stages,
                               1,
                               input.data(),
                               input.size(),
                               sizeof(intmax_t),
                               c_out,
                               32,
                               &written);
        record(_tally,
               same_sequence(cpp_out,
                             c_out,
                             written),
               "transducer: take beyond the source");

        return;
    }

    /*
    compare_quantifiers
      Runs any, all and none through both faces: satisfied early, so that both
    sides must stop; failing at once; holding throughout, so that neither may
    stop; and over an empty range, where quantifiers most often disagree.
    */
    void
    compare_quantifiers(
        parity_tally& _tally
    )
    {
        std::vector<intmax_t> input;
        std::vector<intmax_t> empty;

        input = parity_sample_ten();

        // any: satisfied at the second element
        bool cpp_value = djinterp::any_match<intmax_t>([](intmax_t _x)
                                                       {
                                                           return (_x % 2) == 0;
                                                       }).run(input);
        bool c_value = d_reducer_any(input.data(),
                                     input.size(),
                                     sizeof(intmax_t),
                                     &parity_pred_even,
                                     NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: any");

        // all: fails at the first element
        cpp_value = djinterp::all_match<intmax_t>([](intmax_t _x)
                                                  {
                                                      return (_x % 2) == 0;
                                                  }).run(input);
        c_value   = d_reducer_all(input.data(),
                                  input.size(),
                                  sizeof(intmax_t),
                                  &parity_pred_even,
                                  NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: all (counterexample)");

        // all: holds throughout
        cpp_value = djinterp::all_match<intmax_t>([](intmax_t _x)
                                                  {
                                                      return _x > 0;
                                                  }).run(input);
        c_value   = d_reducer_all(input.data(),
                                  input.size(),
                                  sizeof(intmax_t),
                                  &parity_pred_positive,
                                  NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: all (holds)");

        cpp_value = djinterp::none_match<intmax_t>([](intmax_t _x)
                                                   {
                                                       return (_x % 2) == 0;
                                                   }).run(input);
        c_value   = d_reducer_none(input.data(),
                                   input.size(),
                                   sizeof(intmax_t),
                                   &parity_pred_even,
                                   NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: none");

        // the empty range
        cpp_value = djinterp::all_match<intmax_t>([](intmax_t _x)
                                                  {
                                                      return (_x % 2) == 0;
                                                  }).run(empty);
        c_value   = d_reducer_all(input.data(),
                                  0,
                                  sizeof(intmax_t),
                                  &parity_pred_even,
                                  NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: all over empty is vacuously true on both");

        cpp_value = djinterp::any_match<intmax_t>([](intmax_t _x)
                                                  {
                                                      return (_x % 2) == 0;
                                                  }).run(empty);
        c_value   = d_reducer_any(input.data(),
                                  0,
                                  sizeof(intmax_t),
                                  &parity_pred_even,
                                  NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: any over empty is false on both");

        cpp_value = djinterp::none_match<intmax_t>([](intmax_t _x)
                                                   {
                                                       return (_x % 2) == 0;
                                                   }).run(empty);
        c_value   = d_reducer_none(input.data(),
                                   0,
                                   sizeof(intmax_t),
                                   &parity_pred_even,
                                   NULL);
        record(_tally,
               (cpp_value == c_value),
               "quantifier: none over empty is vacuously true on both");

        return;
    }
}

/*
main
  Every comparison of the two faces, in turn; 0 when none disagrees.
*/
int
main(void)
{
    parity_tally tally;

    tally.m_compared = 0;
    tally.m_agreed   = 0;

    std::printf("djinterp [functional] C / C++ differential parity\n");
    std::printf("  algebra, fold, transducers and quantifiers\n");

    {

        struct dj_monoid m = d_monoid_sum_intmax();
        compare_integer_monoid< djinterp::DSum<intmax_t> >(tally,
                                                           m,
                                                           "sum");

        m = d_monoid_product_intmax();
        compare_integer_monoid< djinterp::DProduct<intmax_t> >(tally,
                                                               m,
                                                               "product");
        m = d_monoid_min_intmax();
        compare_integer_monoid< djinterp::DMin<intmax_t> >(tally,
                                                           m,
                                                           "min");

        m = d_monoid_max_intmax();
        compare_integer_monoid< djinterp::DMax<intmax_t> >(tally,
                                                           m,
                                                           "max");

        m = d_monoid_all();
        compare_bool_monoid< djinterp::DAll >(tally,
                                              m,
                                              "all");

        m = d_monoid_any();
        compare_bool_monoid< djinterp::DAny >(tally,
                                              m,
                                              "any");

        m = d_monoid_min_double();
        compare_double_monoid< djinterp::DMin<double> >(tally,
                                                        m,
                                                        "min_double");

        m = d_monoid_max_double();
        compare_double_monoid< djinterp::DMax<double> >(tally,
                                                        m,
                                                        "max_double");

        m = d_monoid_sum_double();
        compare_double_monoid< djinterp::DSum<double> >(tally,
                                                        m,
                                                        "sum_double");
    }

    compare_transducer_chains(tally);
    compare_quantifiers(tally);
    compare_fold_driver(tally);
    compare_semigroup_without_identity(tally);

    std::printf("\n  %lu / %lu comparisons agreed\n",
                (unsigned long)tally.m_agreed,
                (unsigned long)tally.m_compared);

    if (tally.m_agreed != tally.m_compared)
    {
        return 1;
    }

    return 0;
}
