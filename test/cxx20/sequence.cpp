#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <vector>
#include <version>

namespace yk_container_concepts_test {

namespace cc = yk::container_concepts;

// Each flaw takes away one operation of minimal_sequence, narrows what it accepts, or changes its result.
enum flaw : unsigned long long {
  no_fill_constructor = 1ull << 0,
  no_iterator_constructor = 1ull << 1,
  forward_iterators_only = 1ull << 2,
  no_initializer_list_constructor = 1ull << 3,
  no_range_constructor = 1ull << 4,
  forward_ranges_only = 1ull << 5,
  initializer_list_assignment_returns_void = 1ull << 6,
  no_emplace = 1ull << 7,
  emplace_rvalue_only = 1ull << 8,
  no_copy_insert = 1ull << 9,
  no_fill_insert = 1ull << 10,
  no_iterator_insert = 1ull << 11,
  no_insert_range = 1ull << 12,
  no_initializer_list_insert = 1ull << 13,
  initializer_list_insert_returns_void = 1ull << 14,
  no_erase = 1ull << 15,
  no_range_erase = 1ull << 16,
  erase_returns_void = 1ull << 17,
  no_clear = 1ull << 18,
  no_iterator_assign = 1ull << 19,
  no_assign_range = 1ull << 20,
  no_initializer_list_assign = 1ull << 21,
  initializer_list_assign_returns_int = 1ull << 22,
  no_fill_assign = 1ull << 23,
  emplace_returns_void = 1ull << 24,
  copy_insert_returns_void = 1ull << 25,
  move_insert_returns_void = 1ull << 26,
  fill_insert_returns_void = 1ull << 27,
  iterator_insert_returns_void = 1ull << 28,
  insert_range_returns_void = 1ull << 29,
  range_erase_returns_void = 1ull << 30,
  clear_returns_int = 1ull << 31,
  iterator_assign_returns_int = 1ull << 32,
  assign_range_returns_int = 1ull << 33,
  fill_assign_returns_int = 1ull << 34,
};

constexpr bool has(unsigned long long flaws, flaw f) { return (flaws & f) != 0; }

// R, or Otherwise if Flaws has F.
template<unsigned long long Flaws, flaw F, class R, class Otherwise>
using result_unless = std::conditional_t<has(Flaws, F), Otherwise, R>;

// Meets the sequence container requirements with as little as possible, less its Flaws. Its members that take iterators or
// a range require T to be constructible from their elements, as some implementations do.
template<class T, unsigned long long Flaws = 0>
struct minimal_sequence {
  using value_type = T;
  using reference = T&;
  using const_reference = T const&;
  using iterator = T*;
  using const_iterator = T const*;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;

  minimal_sequence();
  minimal_sequence(size_type, T const&)
    requires (!has(Flaws, no_fill_constructor));
  template<class I>
    requires cc::qualifies_as_input_iterator<I> && std::constructible_from<T, std::iter_reference_t<I>> && (!has(Flaws, no_iterator_constructor))
             && (!has(Flaws, forward_iterators_only) || std::derived_from<typename std::iterator_traits<I>::iterator_category, std::forward_iterator_tag>)
  minimal_sequence(I, I);
  minimal_sequence(std::initializer_list<T>)
    requires (!has(Flaws, no_initializer_list_constructor));
#ifdef __cpp_lib_containers_ranges
  template<class R>
    requires std::constructible_from<T, std::ranges::range_reference_t<R>> && (!has(Flaws, no_range_constructor))
             && (!has(Flaws, forward_ranges_only) || std::ranges::forward_range<R>)
  minimal_sequence(std::from_range_t, R&&);
#endif

  result_unless<Flaws, initializer_list_assignment_returns_void, minimal_sequence&, void> operator=(std::initializer_list<T>);

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;

  size_type size() const;
  size_type max_size() const;
  bool empty() const;

  template<class... Args>
    requires (!has(Flaws, no_emplace)) && (!has(Flaws, emplace_rvalue_only) || (... && !std::is_lvalue_reference_v<Args>))
  result_unless<Flaws, emplace_returns_void, iterator, void> emplace(const_iterator, Args&&...);

  result_unless<Flaws, copy_insert_returns_void, iterator, void> insert(const_iterator, T const&)
    requires (!has(Flaws, no_copy_insert));
  result_unless<Flaws, move_insert_returns_void, iterator, void> insert(const_iterator, T&&);
  result_unless<Flaws, fill_insert_returns_void, iterator, void> insert(const_iterator, size_type, T const&)
    requires (!has(Flaws, no_fill_insert));
  template<class I>
    requires cc::qualifies_as_input_iterator<I> && std::constructible_from<T, std::iter_reference_t<I>> && (!has(Flaws, no_iterator_insert))
  result_unless<Flaws, iterator_insert_returns_void, iterator, void> insert(const_iterator, I, I);
  result_unless<Flaws, initializer_list_insert_returns_void, iterator, void> insert(const_iterator, std::initializer_list<T>)
    requires (!has(Flaws, no_initializer_list_insert));
#ifdef __cpp_lib_containers_ranges
  template<class R>
    requires std::constructible_from<T, std::ranges::range_reference_t<R>> && (!has(Flaws, no_insert_range))
  result_unless<Flaws, insert_range_returns_void, iterator, void> insert_range(const_iterator, R&&);
#endif

  result_unless<Flaws, erase_returns_void, iterator, void> erase(const_iterator)
    requires (!has(Flaws, no_erase));
  result_unless<Flaws, range_erase_returns_void, iterator, void> erase(const_iterator, const_iterator)
    requires (!has(Flaws, no_range_erase));
  result_unless<Flaws, clear_returns_int, void, int> clear()
    requires (!has(Flaws, no_clear));

  template<class I>
    requires cc::qualifies_as_input_iterator<I> && std::constructible_from<T, std::iter_reference_t<I>> && (!has(Flaws, no_iterator_assign))
  result_unless<Flaws, iterator_assign_returns_int, void, int> assign(I, I);
#ifdef __cpp_lib_containers_ranges
  template<class R>
    requires std::constructible_from<T, std::ranges::range_reference_t<R>> && (!has(Flaws, no_assign_range))
  result_unless<Flaws, assign_range_returns_int, void, int> assign_range(R&&);
#endif
  result_unless<Flaws, initializer_list_assign_returns_int, void, int> assign(std::initializer_list<T>)
    requires (!has(Flaws, no_initializer_list_assign));
  result_unless<Flaws, fill_assign_returns_int, void, int> assign(size_type, T const&)
    requires (!has(Flaws, no_fill_assign));

  void swap(minimal_sequence&);

  bool operator==(minimal_sequence const&) const;
};

// Constructible like a sequence container, but without iterators, like cp-library's fixed_capacity_vector.
template<class T>
struct iterator_less_sequence {
  using value_type = T;
  using size_type = std::size_t;

  iterator_less_sequence(size_type, T const&);
  template<class I>
    requires cc::qualifies_as_input_iterator<I>
  iterator_less_sequence(I, I);
  iterator_less_sequence(std::initializer_list<T>);
#ifdef __cpp_lib_containers_ranges
  template<class R>
  iterator_less_sequence(std::from_range_t, R&&);
#endif

  size_type size() const;
  bool empty() const;
};

}  // namespace yk_container_concepts_test

using namespace yk_container_concepts_test;

TEST_CASE("the archetypes are no more than [sequence.reqmts] guarantees")
{
  using iterator = cc::detail::cpp17_input_iterator_archetype<int>;
  STATIC_REQUIRE(std::same_as<std::iterator_traits<iterator>::iterator_category, std::input_iterator_tag>);
  STATIC_REQUIRE(cc::cpp17_input_iterator<iterator>);
  STATIC_REQUIRE(!cc::cpp17_forward_iterator<iterator>);
  STATIC_REQUIRE(std::is_convertible_v<std::iter_reference_t<iterator>, int>);

  using range = cc::detail::input_range_archetype<int>;
  STATIC_REQUIRE(std::ranges::input_range<range>);
  STATIC_REQUIRE(!std::ranges::forward_range<range>);
  STATIC_REQUIRE(!std::copyable<std::ranges::iterator_t<range>>);
  STATIC_REQUIRE(!std::ranges::common_range<range>);
  STATIC_REQUIRE(!std::ranges::sized_range<range>);
  STATIC_REQUIRE(std::is_convertible_v<std::ranges::range_reference_t<range>, int>);
}

TEST_CASE("fill_constructible_container")
{
  STATIC_REQUIRE(cc::fill_constructible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::fill_constructible_container<std::vector<int>, std::allocator<int>>);
  STATIC_REQUIRE(cc::fill_constructible_container<std::vector<int>, std::allocator<int> const&>);
  STATIC_REQUIRE(!cc::fill_constructible_container<std::vector<int>, int*>);
  STATIC_REQUIRE(cc::fill_constructible_container<minimal_sequence<int>>);
  STATIC_REQUIRE(cc::fill_constructible_container<iterator_less_sequence<int>>);
  STATIC_REQUIRE(!cc::fill_constructible_container<minimal_sequence<int, no_fill_constructor>>);
  STATIC_REQUIRE(!cc::fill_constructible_container<std::array<int, 3>>);
}

TEST_CASE("iterator_constructible_container")
{
  STATIC_REQUIRE(cc::iterator_constructible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::iterator_constructible_container<std::vector<int>, std::allocator<int>>);
  STATIC_REQUIRE(!cc::iterator_constructible_container<std::vector<int>, int*>);
  STATIC_REQUIRE(cc::iterator_constructible_container<minimal_sequence<int>>);
  STATIC_REQUIRE(cc::iterator_constructible_container<iterator_less_sequence<int>>);
  STATIC_REQUIRE(!cc::iterator_constructible_container<minimal_sequence<int, no_iterator_constructor>>);
  STATIC_REQUIRE(!cc::iterator_constructible_container<std::array<int, 3>>);

  // [sequence.reqmts]: i and j may be any Cpp17 input iterators.
  STATIC_REQUIRE(!cc::iterator_constructible_container<minimal_sequence<int, forward_iterators_only>>);
}

TEST_CASE("initializer_list_constructible_container")
{
  STATIC_REQUIRE(cc::initializer_list_constructible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::initializer_list_constructible_container<std::vector<int>, std::allocator<int>>);
  STATIC_REQUIRE(!cc::initializer_list_constructible_container<std::vector<int>, int*>);
  STATIC_REQUIRE(cc::initializer_list_constructible_container<minimal_sequence<int>>);
  STATIC_REQUIRE(cc::initializer_list_constructible_container<iterator_less_sequence<int>>);
  STATIC_REQUIRE(!cc::initializer_list_constructible_container<minimal_sequence<int, no_initializer_list_constructor>>);
}

#ifdef __cpp_lib_containers_ranges
TEST_CASE("range_constructible_container")
{
  STATIC_REQUIRE(cc::range_constructible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::range_constructible_container<std::vector<int>, std::allocator<int>>);
  STATIC_REQUIRE(!cc::range_constructible_container<std::vector<int>, int*>);
  STATIC_REQUIRE(cc::range_constructible_container<std::vector<std::unique_ptr<int>>>);
  STATIC_REQUIRE(cc::range_constructible_container<minimal_sequence<int>>);
  STATIC_REQUIRE(cc::range_constructible_container<iterator_less_sequence<int>>);
  STATIC_REQUIRE(!cc::range_constructible_container<minimal_sequence<int, no_range_constructor>>);
  STATIC_REQUIRE(!cc::range_constructible_container<std::array<int, 3>>);

  // [sequence.reqmts]: rg may be any container-compatible-range.
  STATIC_REQUIRE(!cc::range_constructible_container<minimal_sequence<int, forward_ranges_only>>);
}
#endif
