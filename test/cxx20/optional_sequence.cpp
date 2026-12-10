#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <list>
#include <ranges>
#include <set>
#include <string>
#include <type_traits>
#include <vector>
#include <version>

#ifdef __cpp_lib_inplace_vector
#  include <inplace_vector>
#endif

// Its own namespace keeps these test types apart from the ones of the other test files, which share the executable.
namespace yk_container_concepts_test::optional_operations {

namespace cc = yk::container_concepts;

#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202302L
constexpr bool cxx26_wording = true;
#else
constexpr bool cxx26_wording = false;
#endif

#ifdef __cpp_lib_containers_ranges
constexpr bool has_range_members = true;
#else
constexpr bool has_range_members = false;
#endif

// Each flaw narrows what one operation of sequence_operations accepts, or changes its result.
enum flaw : unsigned long long {
  front_returns_value = 1ull << 0,
  const_front_returns_reference = 1ull << 1,
  back_returns_value = 1ull << 2,
  const_back_returns_reference = 1ull << 3,
  emplace_front_returns_void = 1ull << 4,
  emplace_front_without_lvalues = 1ull << 5,
  emplace_front_without_rvalue = 1ull << 6,
  emplace_back_returns_void = 1ull << 7,
  emplace_back_without_lvalues = 1ull << 8,
  emplace_back_without_rvalue = 1ull << 9,
  push_front_returns_bool = 1ull << 10,
  push_front_without_copy = 1ull << 11,
  push_front_without_move = 1ull << 12,
  push_back_returns_bool = 1ull << 13,
  push_back_without_copy = 1ull << 14,
  push_back_without_move = 1ull << 15,
  prepend_range_returns_bool = 1ull << 16,
  prepend_range_forward_only = 1ull << 17,
  append_range_returns_bool = 1ull << 18,
  append_range_forward_only = 1ull << 19,
  pop_front_returns_bool = 1ull << 20,
  pop_back_returns_bool = 1ull << 21,
  index_returns_value = 1ull << 22,
  const_index_returns_reference = 1ull << 23,
  at_returns_value = 1ull << 24,
  const_at_returns_reference = 1ull << 25,
  push_back_returns_reference = 1ull << 26,
};

constexpr bool has(unsigned long long flaws, flaw f) { return (flaws & f) != 0; }

// R, or Otherwise if Flaws has F.
template<unsigned long long Flaws, flaw F, class R, class Otherwise>
using result_unless = std::conditional_t<has(Flaws, F), Otherwise, R>;

template<class... Args>
constexpr bool any_lvalue = (... || std::is_lvalue_reference_v<Args>);

template<class T, class... Args>
constexpr bool any_non_const_rvalue = (... || std::same_as<Args, T>);

// Every optional operation and nothing else, less its Flaws: no iterators, like cp-library's fixed_capacity_vector.
template<class T, unsigned long long Flaws = 0>
struct sequence_operations {
  using value_type = T;
  using reference = T&;
  using const_reference = T const&;
  using size_type = std::size_t;

  result_unless<Flaws, front_returns_value, T&, T> front();
  result_unless<Flaws, const_front_returns_reference, T const&, T&> front() const;
  result_unless<Flaws, back_returns_value, T&, T> back();
  result_unless<Flaws, const_back_returns_reference, T const&, T&> back() const;

  template<class... Args>
    requires (!has(Flaws, emplace_front_without_lvalues) || !any_lvalue<Args...>)
             && (!has(Flaws, emplace_front_without_rvalue) || !any_non_const_rvalue<T, Args...>)
  result_unless<Flaws, emplace_front_returns_void, T&, void> emplace_front(Args&&...);
  template<class... Args>
    requires (!has(Flaws, emplace_back_without_lvalues) || !any_lvalue<Args...>)
             && (!has(Flaws, emplace_back_without_rvalue) || !any_non_const_rvalue<T, Args...>)
  result_unless<Flaws, emplace_back_returns_void, T&, void> emplace_back(Args&&...);

  result_unless<Flaws, push_front_returns_bool, void, bool> push_front(T const&)
    requires (!has(Flaws, push_front_without_copy));
  result_unless<Flaws, push_front_returns_bool, void, bool> push_front(T&&)
    requires (!has(Flaws, push_front_without_move));
  void push_front(T&&)
    requires (has(Flaws, push_front_without_move))
  = delete;
  result_unless<Flaws, push_back_returns_reference, result_unless<Flaws, push_back_returns_bool, void, bool>, T&> push_back(T const&)
    requires (!has(Flaws, push_back_without_copy));
  result_unless<Flaws, push_back_returns_reference, result_unless<Flaws, push_back_returns_bool, void, bool>, T&> push_back(T&&)
    requires (!has(Flaws, push_back_without_move));
  void push_back(T&&)
    requires (has(Flaws, push_back_without_move))
  = delete;

  template<class R>
    requires (!has(Flaws, prepend_range_forward_only) || std::ranges::forward_range<R>)
  result_unless<Flaws, prepend_range_returns_bool, void, bool> prepend_range(R&&);
  template<class R>
    requires (!has(Flaws, append_range_forward_only) || std::ranges::forward_range<R>)
  result_unless<Flaws, append_range_returns_bool, void, bool> append_range(R&&);

  result_unless<Flaws, pop_front_returns_bool, void, bool> pop_front();
  result_unless<Flaws, pop_back_returns_bool, void, bool> pop_back();

  result_unless<Flaws, index_returns_value, T&, T> operator[](size_type);
  result_unless<Flaws, const_index_returns_reference, T const&, T&> operator[](size_type) const;
  result_unless<Flaws, at_returns_value, T&, T> at(size_type);
  result_unless<Flaws, const_at_returns_reference, T const&, T&> at(size_type) const;
};

template<cc::lenient::back_pushable_container X>
constexpr int pick_back_pushable()
{
  return 1;
}

template<cc::back_pushable_container X>
constexpr int pick_back_pushable()
{
  return 2;
}

}  // namespace yk_container_concepts_test::optional_operations

using namespace yk_container_concepts_test::optional_operations;

TEST_CASE("the optional operations need no more than the member types they name")
{
  STATIC_REQUIRE(!cc::container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::front_accessible_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::back_accessible_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::front_emplaceable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::back_emplaceable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::front_pushable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::back_pushable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::range_prependable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::range_appendable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::front_poppable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::back_poppable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::indexable_container<sequence_operations<int>>);
  STATIC_REQUIRE(cc::checked_indexable_container<sequence_operations<int>>);

  STATIC_REQUIRE(!cc::front_accessible_container<int>);
  STATIC_REQUIRE(!cc::indexable_container<int>);
}

TEST_CASE("front_accessible_container")
{
  STATIC_REQUIRE(cc::front_accessible_container<std::string>);
  STATIC_REQUIRE(cc::front_accessible_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::front_accessible_container<std::deque<int>>);
  STATIC_REQUIRE(cc::front_accessible_container<std::forward_list<int>>);
  STATIC_REQUIRE(cc::front_accessible_container<std::list<int>>);
  STATIC_REQUIRE(cc::front_accessible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::front_accessible_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::front_accessible_container<std::set<int>>);

  STATIC_REQUIRE(!cc::front_accessible_container<sequence_operations<int, front_returns_value>>);
  STATIC_REQUIRE(!cc::front_accessible_container<sequence_operations<int, const_front_returns_reference>>);
}

TEST_CASE("back_accessible_container")
{
  STATIC_REQUIRE(cc::back_accessible_container<std::string>);
  STATIC_REQUIRE(cc::back_accessible_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::back_accessible_container<std::deque<int>>);
  STATIC_REQUIRE(cc::back_accessible_container<std::list<int>>);
  STATIC_REQUIRE(cc::back_accessible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::back_accessible_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::back_accessible_container<std::forward_list<int>>);

  STATIC_REQUIRE(!cc::back_accessible_container<sequence_operations<int, back_returns_value>>);
  STATIC_REQUIRE(!cc::back_accessible_container<sequence_operations<int, const_back_returns_reference>>);
}

TEST_CASE("front_emplaceable_container")
{
  STATIC_REQUIRE(cc::front_emplaceable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::front_emplaceable_container<std::forward_list<int>>);
  STATIC_REQUIRE(cc::front_emplaceable_container<std::list<int>>);
  STATIC_REQUIRE(!cc::front_emplaceable_container<std::vector<int>>);

  STATIC_REQUIRE(!cc::front_emplaceable_container<sequence_operations<int, emplace_front_returns_void>>);
  STATIC_REQUIRE(!cc::front_emplaceable_container<sequence_operations<int, emplace_front_without_lvalues>>);
  STATIC_REQUIRE(!cc::front_emplaceable_container<sequence_operations<int, emplace_front_without_rvalue>>);
}

TEST_CASE("back_emplaceable_container")
{
  STATIC_REQUIRE(cc::back_emplaceable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::back_emplaceable_container<std::list<int>>);
  STATIC_REQUIRE(cc::back_emplaceable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::back_emplaceable_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::back_emplaceable_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::back_emplaceable_container<std::array<int, 3>>);

  // basic_string has push_back but no emplace_back.
  STATIC_REQUIRE(!cc::back_emplaceable_container<std::string>);

  STATIC_REQUIRE(!cc::back_emplaceable_container<sequence_operations<int, emplace_back_returns_void>>);
  STATIC_REQUIRE(!cc::back_emplaceable_container<sequence_operations<int, emplace_back_without_lvalues>>);
  STATIC_REQUIRE(!cc::back_emplaceable_container<sequence_operations<int, emplace_back_without_rvalue>>);
}

TEST_CASE("front_pushable_container")
{
  STATIC_REQUIRE(cc::front_pushable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::front_pushable_container<std::forward_list<int>>);
  STATIC_REQUIRE(cc::front_pushable_container<std::list<int>>);
  STATIC_REQUIRE(!cc::front_pushable_container<std::vector<int>>);
  STATIC_REQUIRE(!cc::front_pushable_container<std::string>);

  STATIC_REQUIRE(!cc::front_pushable_container<sequence_operations<int, push_front_returns_bool>>);
  STATIC_REQUIRE(!cc::front_pushable_container<sequence_operations<int, push_front_without_copy>>);
  STATIC_REQUIRE(!cc::front_pushable_container<sequence_operations<int, push_front_without_move>>);
}

TEST_CASE("back_pushable_container")
{
  STATIC_REQUIRE(cc::back_pushable_container<std::string>);
  STATIC_REQUIRE(cc::back_pushable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::back_pushable_container<std::list<int>>);
  STATIC_REQUIRE(cc::back_pushable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::back_pushable_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::back_pushable_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::back_pushable_container<std::array<int, 3>>);

  STATIC_REQUIRE(!cc::back_pushable_container<sequence_operations<int, push_back_returns_bool>>);
  STATIC_REQUIRE(!cc::back_pushable_container<sequence_operations<int, push_back_without_copy>>);
  STATIC_REQUIRE(!cc::back_pushable_container<sequence_operations<int, push_back_without_move>>);

  // C++26 lists inplace_vector, whose push_back returns reference, as providing a.push_back(t), whose result it states as
  // void.
  STATIC_REQUIRE(cc::back_pushable_container<sequence_operations<int, push_back_returns_reference>> == cxx26_wording);
  STATIC_REQUIRE(cc::back_pushable_container<std::vector<int>> == cc::strict::back_pushable_container<std::vector<int>>);
}

TEST_CASE("lenient::back_pushable_container")
{
  // A reference result, as P0843R14 approved for inplace_vector, in every standard.
  STATIC_REQUIRE(cc::lenient::back_pushable_container<sequence_operations<int, push_back_returns_reference>>);

  STATIC_REQUIRE(cc::lenient::back_pushable_container<std::string>);
  STATIC_REQUIRE(cc::lenient::back_pushable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::lenient::back_pushable_container<std::list<int>>);
  STATIC_REQUIRE(cc::lenient::back_pushable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::lenient::back_pushable_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::lenient::back_pushable_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::lenient::back_pushable_container<std::array<int, 3>>);

  STATIC_REQUIRE(!cc::lenient::back_pushable_container<sequence_operations<int, push_back_returns_bool>>);
  STATIC_REQUIRE(!cc::lenient::back_pushable_container<sequence_operations<int, push_back_without_copy>>);
  STATIC_REQUIRE(!cc::lenient::back_pushable_container<sequence_operations<int, push_back_without_move>>);
}

TEST_CASE("the strict back_pushable_container subsumes the lenient one")
{
  STATIC_REQUIRE(pick_back_pushable<std::vector<int>>() == 2);
  STATIC_REQUIRE(pick_back_pushable<sequence_operations<int, push_back_returns_reference>>() == (cxx26_wording ? 2 : 1));
}

TEST_CASE("range_prependable_container")
{
  // The standard containers have prepend_range from C++23, but the concept itself needs nothing from the library.
  STATIC_REQUIRE(cc::range_prependable_container<std::deque<int>> == has_range_members);
  STATIC_REQUIRE(cc::range_prependable_container<std::forward_list<int>> == has_range_members);
  STATIC_REQUIRE(cc::range_prependable_container<std::list<int>> == has_range_members);
  STATIC_REQUIRE(!cc::range_prependable_container<std::vector<int>>);

  // [sequence.reqmts]: rg may be any container-compatible-range.
  STATIC_REQUIRE(!cc::range_prependable_container<sequence_operations<int, prepend_range_forward_only>>);
  STATIC_REQUIRE(!cc::range_prependable_container<sequence_operations<int, prepend_range_returns_bool>>);
}

TEST_CASE("range_appendable_container")
{
  STATIC_REQUIRE(cc::range_appendable_container<std::deque<int>> == has_range_members);
  STATIC_REQUIRE(cc::range_appendable_container<std::list<int>> == has_range_members);
  STATIC_REQUIRE(cc::range_appendable_container<std::vector<int>> == has_range_members);
  STATIC_REQUIRE(cc::range_appendable_container<std::vector<bool>> == has_range_members);
  STATIC_REQUIRE(!cc::range_appendable_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::range_appendable_container<std::array<int, 3>>);

  STATIC_REQUIRE(!cc::range_appendable_container<sequence_operations<int, append_range_forward_only>>);
  STATIC_REQUIRE(!cc::range_appendable_container<sequence_operations<int, append_range_returns_bool>>);
}

TEST_CASE("front_poppable_container")
{
  STATIC_REQUIRE(cc::front_poppable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::front_poppable_container<std::forward_list<int>>);
  STATIC_REQUIRE(cc::front_poppable_container<std::list<int>>);
  STATIC_REQUIRE(!cc::front_poppable_container<std::vector<int>>);

  STATIC_REQUIRE(!cc::front_poppable_container<sequence_operations<int, pop_front_returns_bool>>);
}

TEST_CASE("back_poppable_container")
{
  STATIC_REQUIRE(cc::back_poppable_container<std::string>);
  STATIC_REQUIRE(cc::back_poppable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::back_poppable_container<std::list<int>>);
  STATIC_REQUIRE(cc::back_poppable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::back_poppable_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::back_poppable_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::back_poppable_container<std::array<int, 3>>);

  STATIC_REQUIRE(!cc::back_poppable_container<sequence_operations<int, pop_back_returns_bool>>);
}

TEST_CASE("indexable_container")
{
  STATIC_REQUIRE(cc::indexable_container<std::string>);
  STATIC_REQUIRE(cc::indexable_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::indexable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::indexable_container<std::vector<int>>);
  STATIC_REQUIRE(!cc::indexable_container<std::list<int>>);

  // The results are reference and const_reference, whatever those are.
  STATIC_REQUIRE(cc::indexable_container<std::vector<bool>>);

  STATIC_REQUIRE(!cc::indexable_container<sequence_operations<int, index_returns_value>>);
  STATIC_REQUIRE(!cc::indexable_container<sequence_operations<int, const_index_returns_reference>>);
}

TEST_CASE("checked_indexable_container")
{
  STATIC_REQUIRE(cc::checked_indexable_container<std::string>);
  STATIC_REQUIRE(cc::checked_indexable_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::checked_indexable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::checked_indexable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::checked_indexable_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::checked_indexable_container<std::list<int>>);

  STATIC_REQUIRE(!cc::checked_indexable_container<sequence_operations<int, at_returns_value>>);
  STATIC_REQUIRE(!cc::checked_indexable_container<sequence_operations<int, const_at_returns_reference>>);
}

#ifdef __cpp_lib_inplace_vector
TEST_CASE("inplace_vector and the optional operations")
{
  using X = std::inplace_vector<int, 3>;
  STATIC_REQUIRE(cc::front_accessible_container<X>);
  STATIC_REQUIRE(cc::back_accessible_container<X>);
  STATIC_REQUIRE(cc::back_emplaceable_container<X>);
  STATIC_REQUIRE(cc::back_pushable_container<X>);
  STATIC_REQUIRE(cc::lenient::back_pushable_container<X>);
  STATIC_REQUIRE(cc::range_appendable_container<X>);
  STATIC_REQUIRE(cc::back_poppable_container<X>);
  STATIC_REQUIRE(cc::indexable_container<X>);
  STATIC_REQUIRE(cc::checked_indexable_container<X>);

  // [inplace.vector.overview]
  STATIC_REQUIRE(!cc::front_emplaceable_container<X>);
  STATIC_REQUIRE(!cc::front_pushable_container<X>);
  STATIC_REQUIRE(!cc::range_prependable_container<X>);
  STATIC_REQUIRE(!cc::front_poppable_container<X>);
}
#endif
