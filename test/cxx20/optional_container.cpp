#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <compare>
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <set>
#include <stack>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Its own namespace keeps these test types apart from the ones of the other test files, which share the executable.
namespace yk_container_concepts_test::optional_container {

namespace cc = yk::container_concepts;

#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
constexpr bool cxx20_wording = false;
#else
constexpr bool cxx20_wording = true;
#endif

// Ordered by < alone, which synth-three-way turns into a weak_ordering.
struct less_only {
  bool operator<(less_only const&) const;
};

// Its < yields a type convertible to bool, but not boolean-testable, since its ! does not yield one.
struct untestable_bool {
  operator bool() const;
  void operator!() const;
};

struct untestable_less {
  untestable_bool operator<(untestable_less const&) const;
};

struct unordered {};

enum flaw : unsigned long long {
  non_const_left_operand = 1ull << 0,
  non_const_operands = 1ull << 1,
};

constexpr bool has(unsigned long long flaws, flaw f) { return (flaws & f) != 0; }

// Compares with <=> yielding R, and has the one member type that three_way_comparable_container names.
template<class V, class R, unsigned long long Flaws = 0>
struct three_way_operations {
  using value_type = V;

  R operator<=>(three_way_operations const&) const
    requires (Flaws == 0);
  // Both, since a lone non-const member taking a const right operand is ambiguous with its reversed candidate when both
  // operands are non-const ([over.match.best]).
  R operator<=>(three_way_operations const&)
    requires (has(Flaws, non_const_left_operand));
  R operator<=>(three_way_operations&)
    requires (has(Flaws, non_const_left_operand) || has(Flaws, non_const_operands));
};

}  // namespace yk_container_concepts_test::optional_container

using namespace yk_container_concepts_test::optional_container;

TEST_CASE("three_way_comparable_container")
{
  STATIC_REQUIRE(cc::three_way_comparable_container<three_way_operations<int, std::strong_ordering>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<int, std::weak_ordering>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<three_way_operations<double, std::partial_ordering>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<double, std::strong_ordering>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<three_way_operations<less_only, std::weak_ordering>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<less_only, std::strong_ordering>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<untestable_less, std::weak_ordering>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<unordered, std::strong_ordering>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<unordered, std::weak_ordering>>);

  // C++20 lets both operands be const, while C++23 makes the left one non-const.
  STATIC_REQUIRE(cc::three_way_comparable_container<three_way_operations<int, std::strong_ordering, non_const_left_operand>> == !cxx20_wording);
  STATIC_REQUIRE(!cc::three_way_comparable_container<three_way_operations<int, std::strong_ordering, non_const_operands>>);
}

TEST_CASE("the standard containers and three_way_comparable_container")
{
  STATIC_REQUIRE(cc::three_way_comparable_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::vector<bool>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::vector<double>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::vector<less_only>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::deque<int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::list<int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::forward_list<int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::string>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::set<int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::multiset<int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::map<int, int>>);
  STATIC_REQUIRE(cc::three_way_comparable_container<std::multimap<int, int>>);

  // It needs only value_type and <=>, which stack has.
  STATIC_REQUIRE(cc::three_way_comparable_container<std::stack<int>>);

  STATIC_REQUIRE(!cc::three_way_comparable_container<std::vector<unordered>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<std::unordered_set<int>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<std::unordered_multiset<int>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<std::unordered_map<int, int>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<std::unordered_multimap<int, int>>);
  STATIC_REQUIRE(!cc::three_way_comparable_container<int>);
}
