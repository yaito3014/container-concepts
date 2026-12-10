#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <stack>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <version>

#ifdef __cpp_lib_inplace_vector
#  include <inplace_vector>
#endif

// Its own namespace keeps these test types apart from the ones of the other test files, which share the executable.
namespace yk_container_concepts_test::allocator_aware {

namespace cc = yk::container_concepts;

// Each flaw takes away one member of minimal_allocator_aware, narrows what it accepts, or changes its result.
enum flaw : unsigned long long {
  allocator_of_another_value_type = 1ull << 0,
  get_allocator_returns_reference = 1ull << 1,
  get_allocator_non_const_only = 1ull << 2,
  no_allocator_constructor = 1ull << 3,
  allocator_constructor_from_rvalue_only = 1ull << 4,
  copy_with_allocator_without_lvalue = 1ull << 5,
  copy_with_allocator_without_const_lvalue = 1ull << 6,
  copy_with_allocator_without_const_rvalue = 1ull << 7,
  no_move_with_allocator = 1ull << 8,
};

constexpr bool has(unsigned long long flaws, flaw f) { return (flaws & f) != 0; }

// Meets the allocator-aware container requirements with as little as possible, unless Flaws says otherwise.
template<unsigned long long Flaws = 0>
struct minimal_allocator_aware {
  using value_type = int;
  using reference = int&;
  using const_reference = int const&;
  using iterator = int*;
  using const_iterator = int const*;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;
  using allocator_type = std::conditional_t<has(Flaws, allocator_of_another_value_type), std::allocator<long>, std::allocator<int>>;

  minimal_allocator_aware();
  minimal_allocator_aware(minimal_allocator_aware const&);
  minimal_allocator_aware(minimal_allocator_aware&&);
  minimal_allocator_aware& operator=(minimal_allocator_aware const&);
  minimal_allocator_aware& operator=(minimal_allocator_aware&&);

  explicit minimal_allocator_aware(allocator_type const&)
    requires (!has(Flaws, no_allocator_constructor) && !has(Flaws, allocator_constructor_from_rvalue_only));
  explicit minimal_allocator_aware(allocator_type&&)
    requires (has(Flaws, allocator_constructor_from_rvalue_only));

  minimal_allocator_aware(minimal_allocator_aware const&, allocator_type const&)
    requires (!has(Flaws, copy_with_allocator_without_const_lvalue));
  minimal_allocator_aware(minimal_allocator_aware&, allocator_type const&)
    requires (has(Flaws, copy_with_allocator_without_lvalue))
  = delete;
  minimal_allocator_aware(minimal_allocator_aware&, allocator_type const&)
    requires (has(Flaws, copy_with_allocator_without_const_lvalue));
  minimal_allocator_aware(minimal_allocator_aware const&&, allocator_type const&)
    requires (has(Flaws, copy_with_allocator_without_const_rvalue))
  = delete;
  minimal_allocator_aware(minimal_allocator_aware const&&, allocator_type const&)
    requires (has(Flaws, copy_with_allocator_without_const_lvalue));
  minimal_allocator_aware(minimal_allocator_aware&&, allocator_type const&)
    requires (!has(Flaws, no_move_with_allocator));
  minimal_allocator_aware(minimal_allocator_aware&&, allocator_type const&)
    requires (has(Flaws, no_move_with_allocator))
  = delete;

  std::conditional_t<has(Flaws, get_allocator_returns_reference), allocator_type const&, allocator_type> get_allocator() const
    requires (!has(Flaws, get_allocator_non_const_only));
  allocator_type get_allocator()
    requires (has(Flaws, get_allocator_non_const_only));

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;

  size_type size() const;
  size_type max_size() const;
  bool empty() const;

  void swap(minimal_allocator_aware&);

  bool operator==(minimal_allocator_aware const&) const;
};

template<cc::lenient::allocator_aware_container X>
constexpr int pick()
{
  return 1;
}

template<cc::allocator_aware_container X>
constexpr int pick()
{
  return 2;
}

}  // namespace yk_container_concepts_test::allocator_aware

using namespace yk_container_concepts_test::allocator_aware;

TEST_CASE("allocator_aware_container")
{
  STATIC_REQUIRE(cc::allocator_aware_container<minimal_allocator_aware<>>);

  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<allocator_of_another_value_type>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<get_allocator_returns_reference>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<get_allocator_non_const_only>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<no_allocator_constructor>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<allocator_constructor_from_rvalue_only>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<copy_with_allocator_without_lvalue>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<copy_with_allocator_without_const_lvalue>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<copy_with_allocator_without_const_rvalue>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<minimal_allocator_aware<no_move_with_allocator>>);

  STATIC_REQUIRE(cc::allocator_aware_container<minimal_allocator_aware<>> == cc::strict::allocator_aware_container<minimal_allocator_aware<>>);
}

TEST_CASE("lenient::allocator_aware_container")
{
  STATIC_REQUIRE(cc::lenient::allocator_aware_container<minimal_allocator_aware<>>);
  STATIC_REQUIRE(cc::lenient::allocator_aware_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::allocator_aware_container<std::vector<bool>>);

  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<allocator_of_another_value_type>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<get_allocator_returns_reference>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<get_allocator_non_const_only>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<no_allocator_constructor>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<allocator_constructor_from_rvalue_only>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<copy_with_allocator_without_lvalue>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<copy_with_allocator_without_const_lvalue>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<copy_with_allocator_without_const_rvalue>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<minimal_allocator_aware<no_move_with_allocator>>);
}

TEST_CASE("the standard allocator-aware containers")
{
  STATIC_REQUIRE(cc::allocator_aware_container<std::vector<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::deque<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::list<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::string>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::set<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::multiset<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::map<int, int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::multimap<int, int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::unordered_set<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::unordered_multiset<int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::unordered_map<int, int>>);
  STATIC_REQUIRE(cc::allocator_aware_container<std::unordered_multimap<int, int>>);

  // [container.alloc.reqmts] excludes array and inplace_vector.
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<std::array<int, 3>>);
#ifdef __cpp_lib_inplace_vector
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<std::inplace_vector<int, 3>>);
#endif

  // forward_list has no size(), so it does not meet the container requirements the allocator-aware ones build on.
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<std::forward_list<int>>);

  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<std::stack<int>>);
  STATIC_REQUIRE(!cc::lenient::allocator_aware_container<int>);
}

TEST_CASE("the strict allocator_aware_container subsumes the lenient one")
{
  STATIC_REQUIRE(pick<minimal_allocator_aware<>>() == 2);
  STATIC_REQUIRE(pick<std::vector<bool>>() == 1);
}
