/*******************************************************************************
* djinterp [instantiations]                      instantiations_tests_re_std.cpp
*
*   88 class templates of re_std, each made whole for one set of arguments, so
* that every member of it is compiled, and linked, whether or not another
* suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_re_std.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./instantiations_tests.hpp"
// re_std
#include "../../../../inc/re_std/cpp/array/array.hpp"
#include "../../../../inc/re_std/cpp/bitset/bitset.hpp"
#include "../../../../inc/re_std/cpp/chrono/duration.hpp"
#include "../../../../inc/re_std/cpp/chrono/duration_values.hpp"
#include "../../../../inc/re_std/cpp/expected/bad_expected_access.hpp"
#include "../../../../inc/re_std/cpp/expected/expected.hpp"
#include "../../../../inc/re_std/cpp/expected/unexpected.hpp"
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
#include "../../../../inc/re_std/cpp/ios/stream_types.hpp"
#include "../../../../inc/re_std/cpp/iterator/back_insert_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/basic_const_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/common_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/counted_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/front_insert_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/insert_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/move_iterator.hpp"
#include "../../../../inc/re_std/cpp/iterator/reverse_iterator.hpp"
#include "../../../../inc/re_std/cpp/memory/allocator.hpp"
#include "../../../../inc/re_std/cpp/memory/allocator_traits.hpp"
#include "../../../../inc/re_std/cpp/memory/default_delete.hpp"
#include "../../../../inc/re_std/cpp/memory/enable_shared_from_this.hpp"
#include "../../../../inc/re_std/cpp/memory/pointer_traits.hpp"
#include "../../../../inc/re_std/cpp/memory/shared_ptr.hpp"
#include "../../../../inc/re_std/cpp/memory/unique_ptr.hpp"
#include "../../../../inc/re_std/cpp/memory/weak_ptr.hpp"
#include "../../../../inc/re_std/cpp/optional/optional.hpp"
#include "../../../../inc/re_std/cpp/ranges/adjacent_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/as_const_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/as_rvalue_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/chunk_by_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/chunk_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/drop_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/drop_while_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/elements_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/empty_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/enumerate_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/filter_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/iota_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/join_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/lazy_split_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/owning_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/range_adaptor_closure.hpp"
#include "../../../../inc/re_std/cpp/ranges/ref_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/repeat_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/reverse_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/single_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/slide_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/stride_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/subrange.hpp"
#include "../../../../inc/re_std/cpp/ranges/take_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/take_while_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/transform_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/zip_transform_view.hpp"
#include "../../../../inc/re_std/cpp/ranges/zip_view.hpp"
#include "../../../../inc/re_std/cpp/span/span.hpp"
#include "../../../../inc/re_std/cpp/streambuf/basic_streambuf.hpp"
#include "../../../../inc/re_std/cpp/string_view/basic_string_view.hpp"
#include "../../../../inc/re_std/cpp/string_view/char_traits.hpp"
#include "../../../../inc/re_std/cpp/type_traits/integral_constant.hpp"
#include "../../../../inc/re_std/cpp/utility/in_place_index.hpp"
#include "../../../../inc/re_std/cpp/utility/in_place_type.hpp"
#include "../../../../inc/re_std/cpp/utility/integer_sequence.hpp"
#include "../../../../inc/re_std/cpp/utility/pair.hpp"
#include "../../../../inc/re_std/cpp/variant/variant.hpp"


// re_std/cpp/array/array.hpp
template struct re_std::array<int, 4>;

// re_std/cpp/bitset/bitset.hpp
template class re_std::bitset<4>;

// re_std/cpp/chrono/duration.hpp
template class re_std::chrono::duration<long, re_std::ratio<1, 1000>>;

// re_std/cpp/chrono/duration_values.hpp
template struct re_std::chrono::duration_values<int>;

// re_std/cpp/expected/bad_expected_access.hpp
template class re_std::bad_expected_access<int>;

// re_std/cpp/expected/expected.hpp
template class re_std::expected<int, int>;

// re_std/cpp/expected/unexpected.hpp
template class re_std::unexpected<int>;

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

// re_std/cpp/iterator/back_insert_iterator.hpp
template class re_std::back_insert_iterator<std::vector<int>>;

// re_std/cpp/iterator/basic_const_iterator.hpp
template class re_std::basic_const_iterator<std::vector<int>::iterator>;

// re_std/cpp/iterator/common_iterator.hpp
template class re_std::common_iterator<int*, int>;

// re_std/cpp/iterator/counted_iterator.hpp
template class re_std::counted_iterator<int*>;

// re_std/cpp/iterator/front_insert_iterator.hpp
template class re_std::front_insert_iterator<std::list<int>>;

// re_std/cpp/iterator/insert_iterator.hpp
template class re_std::insert_iterator<std::vector<int>>;

// re_std/cpp/iterator/move_iterator.hpp
template class re_std::move_iterator<int*>;

// re_std/cpp/iterator/reverse_iterator.hpp
template class re_std::reverse_iterator<int*>;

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

// re_std/cpp/memory/unique_ptr.hpp
template class re_std::unique_ptr<int>;

// re_std/cpp/memory/weak_ptr.hpp
template class re_std::weak_ptr<int>;

// re_std/cpp/optional/optional.hpp
template class re_std::optional<int>;

// re_std/cpp/ranges/adjacent_view.hpp
template class re_std::ranges::adjacent_view<std::string, 4>;
template class re_std::ranges::adjacent_transform_view<
    re_std::subrange<int*, int*>,
    int (*)(int, int),
    2>;

// re_std/cpp/ranges/as_const_view.hpp
template class re_std::as_const_view<re_std::subrange<int*, int*>>;

// re_std/cpp/ranges/as_rvalue_view.hpp
template class re_std::as_rvalue_view<re_std::subrange<int*, int*>>;

// re_std/cpp/ranges/chunk_by_view.hpp
template class re_std::chunk_by_view<
    re_std::subrange<int*, int*>,
    bool (*)(int, int)>;

// re_std/cpp/ranges/chunk_view.hpp
template class re_std::chunk_view<std::string>;

// re_std/cpp/ranges/drop_view.hpp
template class re_std::drop_view<std::string>;

// re_std/cpp/ranges/drop_while_view.hpp
template class re_std::drop_while_view<
    re_std::subrange<int*, int*>,
    bool (*)(int)>;

// re_std/cpp/ranges/elements_view.hpp
template class re_std::ranges::elements_view<
    re_std::subrange<std::pair<int, char>*, std::pair<int, char>*>,
    0>;

// re_std/cpp/ranges/empty_view.hpp
template class re_std::empty_view<int>;

// re_std/cpp/ranges/enumerate_view.hpp
template class re_std::ranges::enumerate_view<std::string>;

// re_std/cpp/ranges/filter_view.hpp
template class re_std::filter_view<re_std::subrange<int*, int*>, bool (*)(int)>;

// re_std/cpp/ranges/iota_view.hpp
template class re_std::iota_view<int>;

// re_std/cpp/ranges/join_view.hpp
template class re_std::join_view<re_std::subrange<std::string*, std::string*>>;

// re_std/cpp/ranges/lazy_split_view.hpp
template class re_std::lazy_split_view<std::string, int>;

// re_std/cpp/ranges/owning_view.hpp
template class re_std::owning_view<std::vector<int>>;

// re_std/cpp/ranges/range_adaptor_closure.hpp
template struct re_std::pipe_composition<int, int>;

// re_std/cpp/ranges/ref_view.hpp
template class re_std::ref_view<std::vector<int>>;

// re_std/cpp/ranges/repeat_view.hpp
template class re_std::repeat_view<int>;

// re_std/cpp/ranges/reverse_view.hpp
template class re_std::reverse_view<re_std::subrange<int*, int*>>;

// re_std/cpp/ranges/single_view.hpp
template class re_std::single_view<int>;

// re_std/cpp/ranges/slide_view.hpp
template class re_std::slide_view<std::string>;

// re_std/cpp/ranges/stride_view.hpp
template class re_std::stride_view<std::string>;

// re_std/cpp/ranges/subrange.hpp
template class re_std::subrange<int*>;

// re_std/cpp/ranges/take_view.hpp
template class re_std::take_view<std::string>;

// re_std/cpp/ranges/take_while_view.hpp
template class re_std::take_while_view<
    re_std::subrange<int*, int*>,
    bool (*)(int)>;

// re_std/cpp/ranges/transform_view.hpp
template class re_std::transform_view<std::string, std::function<int(int)>>;

// re_std/cpp/ranges/zip_transform_view.hpp
template class re_std::ranges::zip_transform_view<
    std::function<int(int)>,
    std::string>;

// re_std/cpp/ranges/zip_view.hpp
template class re_std::ranges::zip_view<std::string>;

// re_std/cpp/span/span.hpp
template class re_std::span<int>;

// re_std/cpp/streambuf/basic_streambuf.hpp
template class re_std::basic_streambuf<char>;
template class re_std::basic_streambuf<wchar_t>;

// re_std/cpp/string_view/basic_string_view.hpp
template class re_std::basic_string_view<int>;

// re_std/cpp/string_view/char_traits.hpp
template struct re_std::char_traits<int>;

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

// re_std/cpp/variant/variant.hpp
template class re_std::variant<int>;
