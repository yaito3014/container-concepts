#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <iterator>
#include <list>
#include <map>
#include <set>
#include <stack>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace yk_container_concepts_test {

namespace cc = yk::container_concepts;

#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
constexpr bool cxx20_wording = false;
#else
constexpr bool cxx20_wording = true;
#endif

// Convertible to bool, but not bool.
struct boolish {
  operator bool() const;
};

// Meets the container requirements with as little as possible.
template<class T>
struct minimal_container {
  using value_type = T;
  using reference = T&;
  using const_reference = T const&;
  using iterator = T*;
  using const_iterator = T const*;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;

  size_type size() const;
  size_type max_size() const;
  bool empty() const;

  void swap(minimal_container&);

  bool operator==(minimal_container const&) const;
};

// Has size and empty, but no iterators, like cp-library's fixed_capacity_vector.
struct size_and_empty_only {
  using size_type = std::size_t;
  size_type size() const;
  bool empty() const;
};

struct size_without_empty {
  using size_type = std::size_t;
  size_type size() const;
};

struct size_without_size_type {
  std::size_t size() const;
  bool empty() const;
};

struct empty_returning_boolish {
  using size_type = std::size_t;
  size_type size() const;
  boolish empty() const;
};

// != is declared because a rewritten != requires == to return bool ([over.match.oper]).
struct equality_returning_boolish {
  friend boolish operator==(equality_returning_boolish const&, equality_returning_boolish const&);
  friend boolish operator!=(equality_returning_boolish const&, equality_returning_boolish const&);
};

struct member_swap_returning_int {
  int swap(member_swap_returning_int&);
};

struct free_swap_returning_int {
  void swap(free_swap_returning_int&);
  friend int swap(free_swap_returning_int&, free_swap_returning_int&);
};

struct not_copyable {
  not_copyable() = default;
  not_copyable(not_copyable const&) = delete;
  not_copyable(not_copyable&&) = default;
  not_copyable& operator=(not_copyable const&) = delete;
  not_copyable& operator=(not_copyable&&) = default;
};

struct assignment_returning_void {
  void operator=(assignment_returning_void const&);
};

struct reference_is_a_value : minimal_container<int> {
  using reference = int;
};

struct signed_size_type : minimal_container<int> {
  using size_type = std::ptrdiff_t;
};

struct mutable_const_iterator : minimal_container<int> {
  using minimal_container<int>::begin;
  using minimal_container<int>::end;
  using const_iterator = int*;
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;
};

struct input_iterator_container : minimal_container<int> {
  using iterator = std::istream_iterator<int>;
  using const_iterator = std::istream_iterator<int>;
  iterator begin() const;
  iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;
};

// A Cpp17 forward iterator that is not a std::forward_iterator: [forward.iterators] lets i++ return anything convertible to
// const X&, while std::forward_iterator requires X.
template<bool Const>
struct proxy_postfix_iterator {
  using iterator_category = std::forward_iterator_tag;
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = std::conditional_t<Const, int const*, int*>;
  using reference = std::conditional_t<Const, int const&, int&>;

  struct postfix {
    reference operator*() const;
    operator proxy_postfix_iterator const&() const;
  };

  reference operator*() const;
  proxy_postfix_iterator& operator++();
  postfix operator++(int);
  bool operator==(proxy_postfix_iterator const&) const;
  operator proxy_postfix_iterator<true>() const
    requires (!Const);
};

struct cpp17_only_container : minimal_container<int> {
  using iterator = proxy_postfix_iterator<false>;
  using const_iterator = proxy_postfix_iterator<true>;

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;
};

template<cc::lenient::container C>
constexpr int pick()
{
  return 1;
}

template<cc::container C>
constexpr int pick()
{
  return 2;
}

}  // namespace yk_container_concepts_test

using namespace yk_container_concepts_test;

TEST_CASE("sized_container")
{
  STATIC_REQUIRE(cc::sized_container<std::vector<int>>);
  STATIC_REQUIRE(cc::sized_container<size_and_empty_only>);
  STATIC_REQUIRE(!cc::sized_container<size_without_empty>);
  STATIC_REQUIRE(!cc::sized_container<size_without_size_type>);
  STATIC_REQUIRE(!cc::sized_container<std::forward_list<int>>);

  // C++20 requires empty() to be convertible to bool; C++23 requires bool.
  STATIC_REQUIRE(cc::sized_container<empty_returning_boolish> == cxx20_wording);
}

TEST_CASE("max_sized_container")
{
  STATIC_REQUIRE(cc::max_sized_container<std::vector<int>>);
  STATIC_REQUIRE(cc::max_sized_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::max_sized_container<size_and_empty_only>);
}

TEST_CASE("semiregular_container")
{
  STATIC_REQUIRE(cc::semiregular_container<std::vector<int>>);
  STATIC_REQUIRE(cc::semiregular_container<minimal_container<int>>);
  STATIC_REQUIRE(!cc::semiregular_container<not_copyable>);
  STATIC_REQUIRE(!cc::semiregular_container<assignment_returning_void>);
}

TEST_CASE("equality_comparable_container")
{
  STATIC_REQUIRE(cc::equality_comparable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::equality_comparable_container<minimal_container<int>>);
  STATIC_REQUIRE(!cc::equality_comparable_container<size_and_empty_only>);

  // C++20 requires == to be convertible to bool; C++23 requires bool.
  STATIC_REQUIRE(cc::equality_comparable_container<equality_returning_boolish> == cxx20_wording);
}

TEST_CASE("swappable_container")
{
  STATIC_REQUIRE(cc::swappable_container<std::vector<int>>);
  STATIC_REQUIRE(cc::swappable_container<minimal_container<int>>);
  STATIC_REQUIRE(!cc::swappable_container<member_swap_returning_int>);

  // C++20 requires swap(t, s) to be void; C++23 only that it is equivalent to t.swap(s).
  STATIC_REQUIRE(cc::swappable_container<free_swap_returning_int> == !cxx20_wording);
}

TEST_CASE("iterable_container")
{
  STATIC_REQUIRE(cc::iterable_container<minimal_container<int>>);
  STATIC_REQUIRE(cc::iterable_container<std::set<int>>);
  STATIC_REQUIRE(!cc::iterable_container<size_and_empty_only>);
  STATIC_REQUIRE(!cc::iterable_container<reference_is_a_value>);
  STATIC_REQUIRE(!cc::iterable_container<signed_size_type>);
  STATIC_REQUIRE(!cc::iterable_container<mutable_const_iterator>);
  STATIC_REQUIRE(!cc::iterable_container<input_iterator_container>);
  STATIC_REQUIRE(!cc::iterable_container<std::vector<bool>>);

  STATIC_REQUIRE(cc::lenient::iterable_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::lenient::iterable_container<reference_is_a_value>);
  STATIC_REQUIRE(!cc::lenient::iterable_container<mutable_const_iterator>);
  STATIC_REQUIRE(!cc::lenient::iterable_container<input_iterator_container>);
}

TEST_CASE("the strict concepts are the default")
{
  STATIC_REQUIRE(cc::container<minimal_container<int>> == cc::strict::container<minimal_container<int>>);
  STATIC_REQUIRE(cc::container<std::vector<bool>> == cc::strict::container<std::vector<bool>>);
  STATIC_REQUIRE(cc::iterable_container<std::vector<bool>> == cc::strict::iterable_container<std::vector<bool>>);
}

TEST_CASE("the standard containers are containers")
{
  STATIC_REQUIRE(cc::container<minimal_container<int>>);
  STATIC_REQUIRE(cc::container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::container<std::array<int, 0>>);
  STATIC_REQUIRE(cc::container<std::vector<int>>);
  STATIC_REQUIRE(cc::container<std::deque<int>>);
  STATIC_REQUIRE(cc::container<std::list<int>>);
  STATIC_REQUIRE(cc::container<std::string>);
  STATIC_REQUIRE(cc::container<std::set<int>>);
  STATIC_REQUIRE(cc::container<std::multiset<int>>);
  STATIC_REQUIRE(cc::container<std::map<int, int>>);
  STATIC_REQUIRE(cc::container<std::multimap<int, int>>);
  STATIC_REQUIRE(cc::container<std::unordered_set<int>>);
  STATIC_REQUIRE(cc::container<std::unordered_multiset<int>>);
  STATIC_REQUIRE(cc::container<std::unordered_map<int, int>>);
  STATIC_REQUIRE(cc::container<std::unordered_multimap<int, int>>);

  // A precondition on the element type is not a constraint: the expressions stay well-formed.
  STATIC_REQUIRE(cc::container<std::vector<not_copyable>>);
}

TEST_CASE("what is not a container")
{
  // [forward.list.overview]: forward_list does not provide size().
  STATIC_REQUIRE(!cc::container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::container<std::stack<int>>);
  STATIC_REQUIRE(!cc::container<size_and_empty_only>);
  STATIC_REQUIRE(!cc::container<int>);

  // [container.reqmts] requires reference to be T& and const_reference to be const T&.
  STATIC_REQUIRE(!cc::container<std::vector<bool>>);
}

TEST_CASE("every strict container is a lenient container")
{
  STATIC_REQUIRE(!std::forward_iterator<cpp17_only_container::iterator>);
  STATIC_REQUIRE(cc::container<cpp17_only_container>);
  STATIC_REQUIRE(cc::lenient::container<cpp17_only_container>);

  STATIC_REQUIRE(cc::lenient::container<minimal_container<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::lenient::container<std::array<int, 0>>);
  STATIC_REQUIRE(cc::lenient::container<std::vector<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::deque<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::list<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::string>);
  STATIC_REQUIRE(cc::lenient::container<std::set<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::multiset<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::map<int, int>>);
  STATIC_REQUIRE(cc::lenient::container<std::multimap<int, int>>);
  STATIC_REQUIRE(cc::lenient::container<std::unordered_set<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::unordered_multiset<int>>);
  STATIC_REQUIRE(cc::lenient::container<std::unordered_map<int, int>>);
  STATIC_REQUIRE(cc::lenient::container<std::unordered_multimap<int, int>>);
}

TEST_CASE("vector<bool> is a lenient container")
{
  STATIC_REQUIRE(cc::lenient::container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::lenient::container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::lenient::container<std::stack<int>>);
}

TEST_CASE("the strict container concept subsumes the lenient one")
{
  STATIC_REQUIRE(pick<std::vector<int>>() == 2);
  STATIC_REQUIRE(pick<std::vector<bool>>() == 1);
}
