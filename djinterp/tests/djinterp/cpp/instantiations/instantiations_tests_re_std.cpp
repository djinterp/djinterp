/*******************************************************************************
* djinterp [instantiations]                      instantiations_tests_re_std.cpp
*
*   157 class templates of re_std, each made whole for one set of arguments, so
* that every member of it is compiled, and linked, whether or not another
* suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_re_std.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <istream>  // std::istream, which the stream iterators read
#include <list>     // std::list
#include <ostream>  // std::ostream, which they write to
#include "./instantiations_tests.hpp"
// re_std
#include "../../../../inc/re_std/cpp/algorithm/in_found_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/in_fun_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/in_in_out_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/in_in_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/in_out_out_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/in_out_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/in_value_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/min_max_result.hpp"
#include "../../../../inc/re_std/cpp/algorithm/out_value_result.hpp"
#include "../../../../inc/re_std/cpp/array/array.hpp"
#include "../../../../inc/re_std/cpp/bitset/bitset.hpp"
#include "../../../../inc/re_std/cpp/chrono/clock_cast.hpp"
#include "../../../../inc/re_std/cpp/chrono/duration.hpp"
#include "../../../../inc/re_std/cpp/chrono/duration_values.hpp"
#include "../../../../inc/re_std/cpp/chrono/hh_mm_ss.hpp"
#include "../../../../inc/re_std/cpp/chrono/zoned_time.hpp"
#include "../../../../inc/re_std/cpp/deque/deque.hpp"
#include "../../../../inc/re_std/cpp/expected/bad_expected_access.hpp"
#include "../../../../inc/re_std/cpp/expected/expected.hpp"
#include "../../../../inc/re_std/cpp/expected/unexpected.hpp"
#include "../../../../inc/re_std/cpp/format/format_arg.hpp"
#include "../../../../inc/re_std/cpp/format/format_args.hpp"
#include "../../../../inc/re_std/cpp/format/format_context.hpp"
#include "../../../../inc/re_std/cpp/format/format_parse_context.hpp"
#include "../../../../inc/re_std/cpp/format/format_string.hpp"
#include "../../../../inc/re_std/cpp/format/format_to.hpp"
#include "../../../../inc/re_std/cpp/format/formatter.hpp"
#include "../../../../inc/re_std/cpp/format/range_formatter.hpp"
#include "../../../../inc/re_std/cpp/forward_list/forward_list.hpp"
#include "../../../../inc/re_std/cpp/functional/bit_and.hpp"
#include "../../../../inc/re_std/cpp/functional/bit_not.hpp"
#include "../../../../inc/re_std/cpp/functional/bit_or.hpp"
#include "../../../../inc/re_std/cpp/functional/bit_xor.hpp"
#include "../../../../inc/re_std/cpp/functional/boyer_moore_horspool_searcher.hpp"
#include "../../../../inc/re_std/cpp/functional/boyer_moore_searcher.hpp"
#include "../../../../inc/re_std/cpp/functional/default_searcher.hpp"
#include "../../../../inc/re_std/cpp/functional/divides.hpp"
#include "../../../../inc/re_std/cpp/functional/equal_to.hpp"
#include "../../../../inc/re_std/cpp/functional/greater.hpp"
#include "../../../../inc/re_std/cpp/functional/greater_equal.hpp"
#include "../../../../inc/re_std/cpp/functional/less.hpp"
#include "../../../../inc/re_std/cpp/functional/less_equal.hpp"
#include "../../../../inc/re_std/cpp/functional/logical_and.hpp"
#include "../../../../inc/re_std/cpp/functional/logical_not.hpp"
#include "../../../../inc/re_std/cpp/functional/logical_or.hpp"
#include "../../../../inc/re_std/cpp/functional/minus.hpp"
#include "../../../../inc/re_std/cpp/functional/modulus.hpp"
#include "../../../../inc/re_std/cpp/functional/multiplies.hpp"
#include "../../../../inc/re_std/cpp/functional/negate.hpp"
#include "../../../../inc/re_std/cpp/functional/not_equal_to.hpp"
#include "../../../../inc/re_std/cpp/functional/plus.hpp"
#include "../../../../inc/re_std/cpp/functional/reference_wrapper.hpp"
#include "../../../../inc/re_std/cpp/generator/generator.hpp"
#include "../../../../inc/re_std/cpp/ios/stream_types.hpp"
#include "../../../../inc/re_std/cpp/iterator/back_insert_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/basic_const_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/common_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/counted_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/front_insert_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/insert_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/istream_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/istreambuf_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/move_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/move_sentinel.hpp"
#include "../../../../inc/re_std/cpp/iterator/ostream_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/ostreambuf_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/reverse_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/unreachable_sentinel.hpp"
#include "../../../../inc/re_std/cpp/list/list.hpp"
#include "../../../../inc/re_std/cpp/map/map.hpp"
#include "../../../../inc/re_std/cpp/map/multimap.hpp"
#include "../../../../inc/re_std/cpp/memory/allocation_result.hpp"
#include "../../../../inc/re_std/cpp/memory/allocator.hpp"
#include "../../../../inc/re_std/cpp/memory/allocator_traits.hpp"
#include "../../../../inc/re_std/cpp/memory/default_delete.hpp"
#include "../../../../inc/re_std/cpp/memory/enable_shared_from_this.hpp"
#include "../../../../inc/re_std/cpp/memory/pointer_traits.hpp"
#include "../../../../inc/re_std/cpp/memory/shared_ptr.hpp"
#include "../../../../inc/re_std/cpp/memory/unique_ptr.hpp"
#include "../../../../inc/re_std/cpp/memory/weak_ptr.hpp"
#include "../../../../inc/re_std/cpp/memory_resource/polymorphic_allocator.hpp"
#include "../../../../inc/re_std/cpp/optional/optional.hpp"
#include "../../../../inc/re_std/cpp/queue/priority_queue.hpp"
#include "../../../../inc/re_std/cpp/queue/queue.hpp"
#include "../../../../inc/re_std/cpp/random/binomial_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/cauchy_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/chi_squared_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/discard_block_engine.hpp"
#include "../../../../inc/re_std/cpp/random/discrete_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/exponential_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/extreme_value_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/fisher_f_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/gamma_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/geometric_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/independent_bits_engine.hpp"
#include "../../../../inc/re_std/cpp/random/linear_congruential_engine.hpp"
#include "../../../../inc/re_std/cpp/random/lognormal_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/negative_binomial_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/normal_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/piecewise_constant_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/piecewise_linear_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/poisson_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/shuffle_order_engine.hpp"
#include "../../../../inc/re_std/cpp/random/student_t_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/subtract_with_carry_engine.hpp"
#include "../../../../inc/re_std/cpp/random/uniform_int_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/uniform_real_distribution.hpp"
#include "../../../../inc/re_std/cpp/random/weibull_distribution.hpp"
#include "../../../../inc/re_std/cpp/ranges/adjacent_transform_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/adjacent_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/as_const_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/as_rvalue_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/basic_istream_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/cache_latest_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/cartesian_product_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/chunk_by_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/chunk_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/common_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/concat_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/drop_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/drop_while_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/elements_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/empty_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/enumerate_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/filter_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/iota_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/join_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/join_with_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/lazy_split_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/owning_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/ref_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/repeat_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/reverse_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/single_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/slide_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/split_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/stride_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/subrange.hpp"
#include "../../../../inc/re_std/cpp/ranges/take_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/take_while_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/to_input_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/transform_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/zip_transform_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/zip_view.hpp"
#include "../../../../inc/re_std/cpp/set/multiset.hpp"
#include "../../../../inc/re_std/cpp/set/set.hpp"
#include "../../../../inc/re_std/cpp/span/span.hpp"
#include "../../../../inc/re_std/cpp/stack/stack.hpp"
#include "../../../../inc/re_std/cpp/streambuf/basic_streambuf.hpp"
#include "../../../../inc/re_std/cpp/string/basic_string.hpp"
#include "../../../../inc/re_std/cpp/string_view/basic_string_view.hpp"
#include "../../../../inc/re_std/cpp/string_view/char_traits.hpp"
#include "../../../../inc/re_std/cpp/tuple/tuple.hpp"
#include "../../../../inc/re_std/cpp/type_traits/integral_constant.hpp"
#include "../../../../inc/re_std/cpp/utility/in_place_index.hpp"
#include "../../../../inc/re_std/cpp/utility/in_place_type.hpp"
#include "../../../../inc/re_std/cpp/utility/integer_sequence.hpp"
#include "../../../../inc/re_std/cpp/utility/pair.hpp"
#include "../../../../inc/re_std/cpp/valarray/gslice_array.hpp"
#include "../../../../inc/re_std/cpp/valarray/indirect_array.hpp"
#include "../../../../inc/re_std/cpp/valarray/mask_array.hpp"
#include "../../../../inc/re_std/cpp/valarray/slice_array.hpp"
#include "../../../../inc/re_std/cpp/valarray/valarray.hpp"
#include "../../../../inc/re_std/cpp/variant/variant.hpp"
#include "../../../../inc/re_std/cpp/vector/vector.hpp"
#include "../../../../inc/re_std/cpp/vector/vector_bool.hpp"


// re_std/cpp/algorithm/in_found_result.hpp
template struct re_std::ranges::in_found_result<int*>;

// re_std/cpp/algorithm/in_fun_result.hpp
template struct re_std::ranges::in_fun_result<int*, bool (*)(int)>;

// re_std/cpp/algorithm/in_in_out_result.hpp
template struct re_std::ranges::in_in_out_result<int*, char*, long*>;

// re_std/cpp/algorithm/in_in_result.hpp
template struct re_std::ranges::in_in_result<int*, char*>;

// re_std/cpp/algorithm/in_out_out_result.hpp
template struct re_std::ranges::in_out_out_result<int*, char*, long*>;

// re_std/cpp/algorithm/in_out_result.hpp
template struct re_std::ranges::in_out_result<int*, char*>;

// re_std/cpp/algorithm/in_value_result.hpp
template struct re_std::ranges::in_value_result<int*, std::string>;

// re_std/cpp/algorithm/min_max_result.hpp
template struct re_std::ranges::min_max_result<int*>;

// re_std/cpp/algorithm/out_value_result.hpp
template struct re_std::ranges::out_value_result<int*, int>;

// re_std/cpp/array/array.hpp
template struct re_std::array<int, 4>;

// re_std/cpp/bitset/bitset.hpp
template class re_std::bitset<4>;

// re_std/cpp/chrono/clock_cast.hpp
template struct re_std::chrono::clock_time_conversion<
    re_std::chrono::utc_clock,
    re_std::chrono::tai_clock>;

// re_std/cpp/chrono/duration.hpp
template class re_std::chrono::duration<long, re_std::ratio<1, 1000>>;

// re_std/cpp/chrono/duration_values.hpp
template struct re_std::chrono::duration_values<int>;

// re_std/cpp/chrono/hh_mm_ss.hpp
template class re_std::chrono::hh_mm_ss<re_std::chrono::milliseconds>;

// re_std/cpp/chrono/zoned_time.hpp
template class re_std::chrono::zoned_time<re_std::chrono::seconds>;

// re_std/cpp/deque/deque.hpp
template class re_std::deque<int>;

// re_std/cpp/expected/bad_expected_access.hpp
template class re_std::bad_expected_access<int>;

// re_std/cpp/expected/expected.hpp
template class re_std::expected<int, int>;

// re_std/cpp/expected/expected_void.hpp
template class re_std::expected<void, int>;

// re_std/cpp/expected/unexpected.hpp
template class re_std::unexpected<int>;

// re_std/cpp/format/format_arg.hpp
template class re_std::basic_format_arg<re_std::format_context>;

// re_std/cpp/format/format_args.hpp
template class re_std::basic_format_args<re_std::format_context>;

// re_std/cpp/format/format_context.hpp
template class re_std::basic_format_context<char*, char>;

// re_std/cpp/format/format_parse_context.hpp
template class re_std::basic_format_parse_context<char>;

// re_std/cpp/format/format_string.hpp
template class re_std::basic_format_string<char, int>;
template class re_std::basic_dynamic_format_string<char>;

// re_std/cpp/format/format_to.hpp
template struct re_std::format_to_n_result<char*>;

// re_std/cpp/format/formatter.hpp
template struct re_std::formatter<int, char>;

// re_std/cpp/format/range_formatter.hpp
template class re_std::range_formatter<int, char>;

// re_std/cpp/forward_list/forward_list.hpp
template class re_std::forward_list<int>;

// re_std/cpp/functional/bit_and.hpp
template struct re_std::bit_and<int>;

// re_std/cpp/functional/bit_not.hpp
template struct re_std::bit_not<int>;

// re_std/cpp/functional/bit_or.hpp
template struct re_std::bit_or<int>;

// re_std/cpp/functional/bit_xor.hpp
template struct re_std::bit_xor<int>;

// re_std/cpp/functional/boyer_moore_horspool_searcher.hpp
template class re_std::boyer_moore_horspool_searcher<
    std::vector<int>::iterator>;

// re_std/cpp/functional/boyer_moore_searcher.hpp
template class re_std::boyer_moore_searcher<std::vector<int>::iterator>;

// re_std/cpp/functional/default_searcher.hpp
template class re_std::default_searcher<int>;

// re_std/cpp/functional/divides.hpp
template struct re_std::divides<int>;

// re_std/cpp/functional/equal_to.hpp
template struct re_std::equal_to<int>;

// re_std/cpp/functional/greater.hpp
template struct re_std::greater<int>;

// re_std/cpp/functional/greater_equal.hpp
template struct re_std::greater_equal<int>;

// re_std/cpp/functional/less.hpp
template struct re_std::less<int>;

// re_std/cpp/functional/less_equal.hpp
template struct re_std::less_equal<int>;

// re_std/cpp/functional/logical_and.hpp
template struct re_std::logical_and<int>;

// re_std/cpp/functional/logical_not.hpp
template struct re_std::logical_not<int>;

// re_std/cpp/functional/logical_or.hpp
template struct re_std::logical_or<int>;

// re_std/cpp/functional/minus.hpp
template struct re_std::minus<int>;

// re_std/cpp/functional/modulus.hpp
template struct re_std::modulus<int>;

// re_std/cpp/functional/multiplies.hpp
template struct re_std::multiplies<int>;

// re_std/cpp/functional/negate.hpp
template struct re_std::negate<int>;

// re_std/cpp/functional/not_equal_to.hpp
template struct re_std::not_equal_to<int>;

// re_std/cpp/functional/plus.hpp
template struct re_std::plus<int>;

// re_std/cpp/functional/reference_wrapper.hpp
template class re_std::reference_wrapper<int>;

// re_std/cpp/ios/stream_types.hpp
template class re_std::fpos<int>;

// re_std/cpp/generator/generator.hpp
template class re_std::generator<int>;
template class re_std::generator<const int&, int, std::allocator<char>>;

// re_std/cpp/iterator/back_insert_iterator.hpp
template class re_std::back_insert_iterator<std::vector<int>>;

// re_std/cpp/iterator/basic_const_iterator.hpp
template class re_std::basic_const_iterator<std::vector<int>::iterator>;

// re_std/cpp/iterator/common_iterator.hpp
template class re_std::common_iterator<int*, re_std::unreachable_sentinel_t>;

// re_std/cpp/iterator/counted_iterator.hpp
template class re_std::counted_iterator<int*>;

// re_std/cpp/iterator/front_insert_iterator.hpp
template class re_std::front_insert_iterator<std::list<int>>;

// re_std/cpp/iterator/insert_iterator.hpp
template class re_std::insert_iterator<std::vector<int>>;

// re_std/cpp/iterator/istream_iterator.hpp
template class re_std::istream_iterator<int>;

// re_std/cpp/iterator/istreambuf_iterator.hpp
template class re_std::istreambuf_iterator<char>;

// re_std/cpp/iterator/move_iterator.hpp
template class re_std::move_iterator<int*>;

// re_std/cpp/iterator/move_sentinel.hpp
template class re_std::move_sentinel<int*>;

// re_std/cpp/iterator/ostream_iterator.hpp
template class re_std::ostream_iterator<int>;

// re_std/cpp/iterator/ostreambuf_iterator.hpp
template class re_std::ostreambuf_iterator<char>;

// re_std/cpp/iterator/reverse_iterator.hpp
template class re_std::reverse_iterator<int*>;

// re_std/cpp/list/list.hpp
template class re_std::list<int>;

// re_std/cpp/map/map.hpp, and what it has with multimap
template class re_std::map<int, char>;
template class re_std::internal::ordered_pairs
               <
                   int, char, re_std::less<int>,
                   re_std::allocator<re_std::pair<const int, char> >, true
               >;

// re_std/cpp/map/multimap.hpp
template class re_std::multimap<int, char>;

// re_std/cpp/memory/allocation_result.hpp
template struct re_std::allocation_result<int*>;

// re_std/cpp/memory/allocator.hpp
template class re_std::allocator<int>;

// re_std/cpp/memory/allocator_traits.hpp
template struct re_std::allocator_traits<std::allocator<int>>;

// re_std/cpp/memory/default_delete.hpp
template struct re_std::default_delete<int>;

// re_std/cpp/memory/enable_shared_from_this.hpp
template class re_std::enable_shared_from_this<int>;

// re_std/cpp/memory/pointer_traits.hpp
template struct re_std::pointer_traits<int*>;

// re_std/cpp/memory/shared_ptr.hpp
template class re_std::shared_ptr<int>;
template class re_std::shared_ptr<int[]>;
template class re_std::shared_ptr<int[3]>;

// re_std/cpp/memory/unique_ptr.hpp
template class re_std::unique_ptr<int>;
template class re_std::unique_ptr<int[]>;
template class re_std::unique_ptr<int, void (*)(int*)>;

// re_std/cpp/memory/weak_ptr.hpp
template class re_std::weak_ptr<int>;
template class re_std::weak_ptr<int[]>;

// re_std/cpp/memory_resource/polymorphic_allocator.hpp
template class re_std::pmr::polymorphic_allocator<int>;

// re_std/cpp/optional/optional.hpp
template class re_std::optional<int>;

// re_std/cpp/optional/optional_reference.hpp
template class re_std::optional<int&>;

// re_std/cpp/queue/priority_queue.hpp
template class re_std::priority_queue<int>;

// re_std/cpp/queue/queue.hpp
template class re_std::queue<int>;

// re_std/cpp/random/binomial_distribution.hpp
template class re_std::binomial_distribution<int>;

// re_std/cpp/random/cauchy_distribution.hpp
template class re_std::cauchy_distribution<double>;

// re_std/cpp/random/chi_squared_distribution.hpp
template class re_std::chi_squared_distribution<double>;

// re_std/cpp/random/discard_block_engine.hpp
template class re_std::discard_block_engine<re_std::ranlux24_base, 223, 23>;

// re_std/cpp/random/discrete_distribution.hpp
template class re_std::discrete_distribution<int>;

// re_std/cpp/random/exponential_distribution.hpp
template class re_std::exponential_distribution<double>;

// re_std/cpp/random/extreme_value_distribution.hpp
template class re_std::extreme_value_distribution<double>;

// re_std/cpp/random/fisher_f_distribution.hpp
template class re_std::fisher_f_distribution<double>;

// re_std/cpp/random/gamma_distribution.hpp
template class re_std::gamma_distribution<double>;

// re_std/cpp/random/geometric_distribution.hpp
template class re_std::geometric_distribution<int>;

// re_std/cpp/random/independent_bits_engine.hpp
template class re_std::independent_bits_engine<
    re_std::minstd_rand,
    40,
    unsigned long long>;

// re_std/cpp/random/linear_congruential_engine.hpp
template class re_std::linear_congruential_engine<
    unsigned int,
    48271,
    0,
    2147483647>;

// re_std/cpp/random/lognormal_distribution.hpp
template class re_std::lognormal_distribution<double>;

// re_std/cpp/random/negative_binomial_distribution.hpp
template class re_std::negative_binomial_distribution<int>;

// re_std/cpp/random/normal_distribution.hpp
template class re_std::normal_distribution<double>;

// re_std/cpp/random/piecewise_constant_distribution.hpp
template class re_std::piecewise_constant_distribution<double>;

// re_std/cpp/random/piecewise_linear_distribution.hpp
template class re_std::piecewise_linear_distribution<double>;

// re_std/cpp/random/poisson_distribution.hpp
template class re_std::poisson_distribution<int>;

// re_std/cpp/random/shuffle_order_engine.hpp
template class re_std::shuffle_order_engine<re_std::minstd_rand0, 256>;

// re_std/cpp/random/student_t_distribution.hpp
template class re_std::student_t_distribution<double>;

// re_std/cpp/random/subtract_with_carry_engine.hpp
template class re_std::subtract_with_carry_engine<unsigned int, 24, 10, 24>;

// re_std/cpp/random/uniform_int_distribution.hpp
template class re_std::uniform_int_distribution<int>;

// re_std/cpp/random/uniform_real_distribution.hpp
template class re_std::uniform_real_distribution<double>;

// re_std/cpp/random/weibull_distribution.hpp
template class re_std::weibull_distribution<double>;

// re_std/cpp/ranges/adjacent_transform_view.hpp
template class re_std::ranges::adjacent_transform_view<
    re_std::subrange<int*>,
    int (*)(int, int),
    2>;

// re_std/cpp/ranges/adjacent_view.hpp
template class re_std::ranges::adjacent_view<re_std::ref_view<std::string>, 4>;

// re_std/cpp/ranges/as_const_view.hpp
template class re_std::ranges::as_const_view<re_std::subrange<int*>>;

// re_std/cpp/ranges/as_rvalue_view.hpp
template class re_std::ranges::as_rvalue_view<re_std::subrange<int*>>;

// re_std/cpp/ranges/basic_istream_view.hpp
template class re_std::ranges::basic_istream_view<int, char>;

// re_std/cpp/ranges/cache_latest_view.hpp
template class re_std::ranges::cache_latest_view<re_std::subrange<int*>>;

// re_std/cpp/ranges/cartesian_product_view.hpp
template class re_std::ranges::cartesian_product_view<
    re_std::subrange<int*>,
    re_std::ref_view<std::string>>;

// re_std/cpp/ranges/chunk_by_view.hpp
template class re_std::ranges::chunk_by_view<
    re_std::subrange<int*>,
    bool (*)(int, int)>;

// re_std/cpp/ranges/chunk_view.hpp
template class re_std::ranges::chunk_view<re_std::ref_view<std::string>>;
template class re_std::ranges::chunk_view<re_std::ranges::istream_view<int>>;

// re_std/cpp/ranges/common_view.hpp
template class re_std::ranges::common_view<
    re_std::ranges::take_while_view<re_std::subrange<int*>, bool (*)(int)>>;

// re_std/cpp/ranges/concat_view.hpp
template class re_std::ranges::concat_view<
    re_std::subrange<int*>,
    re_std::ref_view<std::list<int>>>;

// re_std/cpp/ranges/drop_view.hpp
template class re_std::ranges::drop_view<re_std::ref_view<std::string>>;

// re_std/cpp/ranges/drop_while_view.hpp
template class re_std::ranges::drop_while_view<
    re_std::subrange<int*>,
    bool (*)(int)>;

// re_std/cpp/ranges/elements_view.hpp
template class re_std::ranges::elements_view<
    re_std::subrange<std::pair<int, char>*>,
    0>;

// re_std/cpp/ranges/empty_view.hpp
template class re_std::ranges::empty_view<int>;

// re_std/cpp/ranges/enumerate_view.hpp
template class re_std::ranges::enumerate_view<re_std::ref_view<std::string>>;

// re_std/cpp/ranges/filter_view.hpp
template class re_std::ranges::filter_view<
    re_std::subrange<int*>,
    bool (*)(int)>;

// re_std/cpp/ranges/iota_view.hpp
template class re_std::ranges::iota_view<int>;
template class re_std::ranges::iota_view<int, int>;

// re_std/cpp/ranges/join_view.hpp
template class re_std::ranges::join_view<re_std::subrange<std::string*>>;

// re_std/cpp/ranges/join_with_view.hpp
template class re_std::ranges::join_with_view<
    re_std::subrange<std::string*>,
    re_std::single_view<char>>;

// re_std/cpp/ranges/lazy_split_view.hpp
template class re_std::ranges::lazy_split_view<
    re_std::ref_view<std::string>,
    re_std::single_view<char>>;

// re_std/cpp/ranges/owning_view.hpp
template class re_std::ranges::owning_view<std::vector<int>>;

// re_std/cpp/ranges/ref_view.hpp
template class re_std::ranges::ref_view<std::vector<int>>;

// re_std/cpp/ranges/repeat_view.hpp
template class re_std::ranges::repeat_view<int>;
template class re_std::ranges::repeat_view<int, int>;

// re_std/cpp/ranges/reverse_view.hpp
template class re_std::ranges::reverse_view<re_std::subrange<int*>>;

// re_std/cpp/ranges/single_view.hpp
template class re_std::ranges::single_view<int>;

// re_std/cpp/ranges/slide_view.hpp
template class re_std::ranges::slide_view<re_std::ref_view<std::string>>;

// re_std/cpp/ranges/split_view.hpp
template class re_std::ranges::split_view<
    re_std::ref_view<std::string>,
    re_std::single_view<char>>;

// re_std/cpp/ranges/stride_view.hpp
template class re_std::ranges::stride_view<re_std::ref_view<std::string>>;

// re_std/cpp/ranges/subrange.hpp
template class re_std::subrange<int*>;
template class re_std::subrange<int*, re_std::unreachable_sentinel_t>;

// re_std/cpp/ranges/take_view.hpp
template class re_std::ranges::take_view<re_std::ref_view<std::string>>;

// re_std/cpp/ranges/take_while_view.hpp
template class re_std::ranges::take_while_view<
    re_std::subrange<int*>,
    bool (*)(int)>;

// re_std/cpp/ranges/to_input_view.hpp
template class re_std::ranges::to_input_view<re_std::subrange<int*>>;

// re_std/cpp/ranges/transform_view.hpp
template class re_std::ranges::transform_view<
    re_std::ref_view<std::string>,
    std::function<int(int)>>;

// re_std/cpp/ranges/zip_transform_view.hpp
template class re_std::ranges::zip_transform_view<
    std::function<int(int, int)>,
    re_std::ref_view<std::string>,
    re_std::subrange<int*>>;

// re_std/cpp/ranges/zip_view.hpp
template class re_std::ranges::zip_view<
    re_std::ref_view<std::string>,
    re_std::subrange<int*>>;

// re_std/cpp/set/multiset.hpp, and what it has with set
template class re_std::multiset<int>;
template class re_std::internal::ordered_container
               <
                   int, int, re_std::internal::key_whole, re_std::less<int>,
                   re_std::allocator<int>, false
               >;

// re_std/cpp/set/set.hpp
template class re_std::set<int>;

// re_std/cpp/span/span.hpp
template class re_std::span<int>;
template class re_std::span<const int, 4>;

// re_std/cpp/stack/stack.hpp
template class re_std::stack<int>;

// re_std/cpp/streambuf/basic_streambuf.hpp
template class re_std::basic_streambuf<char>;
template class re_std::basic_streambuf<wchar_t>;

// re_std/cpp/string/basic_string.hpp
template class re_std::basic_string<char>;

// re_std/cpp/string_view/basic_string_view.hpp
template class re_std::basic_string_view<int>;

// re_std/cpp/string_view/char_traits.hpp
template struct re_std::char_traits<int>;

// re_std/cpp/tuple/tuple.hpp
template class re_std::tuple<int, char, long>;
template class re_std::tuple<int&, const char&>;

// re_std/cpp/type_traits/integral_constant.hpp
template struct re_std::integral_constant<int, 4>;

// re_std/cpp/utility/in_place_index.hpp
template struct re_std::in_place_index_t<4>;

// re_std/cpp/utility/in_place_type.hpp
template struct re_std::in_place_type_t<int>;

// re_std/cpp/utility/integer_sequence.hpp
template struct re_std::integer_sequence<int, 4>;

// re_std/cpp/utility/pair.hpp
template struct re_std::pair<int, int>;
template struct re_std::pair<int&, char&>;

// re_std/cpp/valarray/gslice_array.hpp
template class re_std::gslice_array<int>;

// re_std/cpp/valarray/indirect_array.hpp
template class re_std::indirect_array<int>;

// re_std/cpp/valarray/mask_array.hpp
template class re_std::mask_array<int>;

// re_std/cpp/valarray/slice_array.hpp
template class re_std::slice_array<int>;

// re_std/cpp/valarray/valarray.hpp
template class re_std::valarray<int>;

// re_std/cpp/variant/variant.hpp
template class re_std::variant<int>;
template class re_std::variant<int, long>;

// re_std/cpp/vector/vector.hpp
template class re_std::vector<int>;

// re_std/cpp/vector/vector_bool.hpp
template class re_std::vector<bool>;
