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
#include <version>

#ifdef __cpp_lib_inplace_vector
#  include <inplace_vector>
#endif

// Its own namespace keeps these test types apart from the ones of the other test files, which share the executable.
namespace yk_container_concepts_test::reversible {

namespace cc = yk::container_concepts;

// Each flaw changes the iterator types or one other member of minimal_reversible.
enum flaw : unsigned long long {
  forward_iterators = 1ull << 0,
  reverse_iterator_of_const_iterator = 1ull << 1,
  const_reverse_iterator_of_iterator = 1ull << 2,
  rbegin_returns_const_reverse_iterator = 1ull << 3,
  const_rbegin_returns_reverse_iterator = 1ull << 4,
  rend_returns_const_reverse_iterator = 1ull << 5,
  const_rend_returns_reverse_iterator = 1ull << 6,
  crbegin_returns_reverse_iterator = 1ull << 7,
  crend_returns_reverse_iterator = 1ull << 8,
  non_const_crbegin_returns_reverse_iterator = 1ull << 9,
  crbegin_non_const_only = 1ull << 10,
  non_const_crend_returns_reverse_iterator = 1ull << 11,
  crend_non_const_only = 1ull << 12,
  iterator_category_forward = 1ull << 13,
};

constexpr bool has(unsigned long long flaws, flaw f) { return (flaws & f) != 0; }

template<unsigned long long Flaws, flaw F, class R, class Otherwise>
using result_unless = std::conditional_t<has(Flaws, F), Otherwise, R>;

// A std::bidirectional_iterator whose iterator_category declares only a forward iterator.
template<bool Const>
struct bidirectional_concept_iterator {
  using iterator_category = std::forward_iterator_tag;
  using iterator_concept = std::bidirectional_iterator_tag;
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = std::conditional_t<Const, int const*, int*>;
  using reference = std::conditional_t<Const, int const&, int&>;

  reference operator*() const;
  bidirectional_concept_iterator& operator++();
  bidirectional_concept_iterator operator++(int);
  bidirectional_concept_iterator& operator--();
  bidirectional_concept_iterator operator--(int);
  bool operator==(bidirectional_concept_iterator const&) const;
  operator bidirectional_concept_iterator<true>() const
    requires (!Const);
};

template<bool Const, unsigned long long Flaws>
using iterator_for = std::conditional_t<
    has(Flaws, forward_iterators), std::conditional_t<Const, std::forward_list<int>::const_iterator, std::forward_list<int>::iterator>,
    std::conditional_t<has(Flaws, iterator_category_forward), bidirectional_concept_iterator<Const>, std::conditional_t<Const, int const*, int*>>>;

// Meets the reversible container requirements with as little as possible, unless Flaws says otherwise.
template<unsigned long long Flaws = 0>
struct minimal_reversible {
  using value_type = int;
  using reference = int&;
  using const_reference = int const&;
  using iterator = iterator_for<false, Flaws>;
  using const_iterator = iterator_for<true, Flaws>;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;
  using reverse_iterator = std::reverse_iterator<result_unless<Flaws, reverse_iterator_of_const_iterator, iterator, const_iterator>>;
  using const_reverse_iterator = std::reverse_iterator<result_unless<Flaws, const_reverse_iterator_of_iterator, const_iterator, iterator>>;

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;

  result_unless<Flaws, rbegin_returns_const_reverse_iterator, reverse_iterator, const_reverse_iterator> rbegin();
  result_unless<Flaws, rend_returns_const_reverse_iterator, reverse_iterator, const_reverse_iterator> rend();
  result_unless<Flaws, const_rbegin_returns_reverse_iterator, const_reverse_iterator, reverse_iterator> rbegin() const;
  result_unless<Flaws, const_rend_returns_reverse_iterator, const_reverse_iterator, reverse_iterator> rend() const;
  result_unless<Flaws, crbegin_returns_reverse_iterator, const_reverse_iterator, reverse_iterator> crbegin() const
    requires (!has(Flaws, crbegin_non_const_only));
  reverse_iterator crbegin()
    requires (has(Flaws, non_const_crbegin_returns_reverse_iterator));
  const_reverse_iterator crbegin()
    requires (has(Flaws, crbegin_non_const_only));
  result_unless<Flaws, crend_returns_reverse_iterator, const_reverse_iterator, reverse_iterator> crend() const
    requires (!has(Flaws, crend_non_const_only));
  reverse_iterator crend()
    requires (has(Flaws, non_const_crend_returns_reverse_iterator));
  const_reverse_iterator crend()
    requires (has(Flaws, crend_non_const_only));

  size_type size() const;
  size_type max_size() const;
  bool empty() const;

  void swap(minimal_reversible&);

  bool operator==(minimal_reversible const&) const;
};

// A Cpp17 bidirectional iterator that is not a std::bidirectional_iterator: [bidirectional.iterators] lets i++ and i-- return
// anything convertible to const X&, while std::bidirectional_iterator requires X.
template<bool Const>
struct proxy_postfix_iterator {
  using iterator_category = std::bidirectional_iterator_tag;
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
  proxy_postfix_iterator& operator--();
  postfix operator--(int);
  bool operator==(proxy_postfix_iterator const&) const;
  operator proxy_postfix_iterator<true>() const
    requires (!Const);
};

struct cpp17_only_reversible : minimal_reversible<> {
  using iterator = proxy_postfix_iterator<false>;
  using const_iterator = proxy_postfix_iterator<true>;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;

  reverse_iterator rbegin();
  reverse_iterator rend();
  const_reverse_iterator rbegin() const;
  const_reverse_iterator rend() const;
  const_reverse_iterator crbegin() const;
  const_reverse_iterator crend() const;
};

template<cc::lenient::reversible_container X>
constexpr int pick()
{
  return 1;
}

template<cc::reversible_container X>
constexpr int pick()
{
  return 2;
}

}  // namespace yk_container_concepts_test::reversible

using namespace yk_container_concepts_test::reversible;

TEST_CASE("reversible_container")
{
  STATIC_REQUIRE(cc::reversible_container<minimal_reversible<>>);

  // Each flawed variant is still a container, so only the reversible container requirements reject it.
  STATIC_REQUIRE(cc::container<minimal_reversible<forward_iterators>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<forward_iterators>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<reverse_iterator_of_const_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<const_reverse_iterator_of_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<rbegin_returns_const_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<const_rbegin_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<rend_returns_const_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<const_rend_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<crbegin_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<crend_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<non_const_crbegin_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<crbegin_non_const_only>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<non_const_crend_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<crend_non_const_only>>);

  STATIC_REQUIRE(cc::reversible_container<cpp17_only_reversible>);

  STATIC_REQUIRE(cc::container<minimal_reversible<iterator_category_forward>>);
  STATIC_REQUIRE(!cc::reversible_container<minimal_reversible<iterator_category_forward>>);

  STATIC_REQUIRE(cc::reversible_container<minimal_reversible<>> == cc::strict::reversible_container<minimal_reversible<>>);
}

TEST_CASE("lenient::reversible_container")
{
  STATIC_REQUIRE(cc::lenient::reversible_container<minimal_reversible<>>);
  STATIC_REQUIRE(cc::lenient::reversible_container<cpp17_only_reversible>);
  STATIC_REQUIRE(cc::lenient::reversible_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::reversible_container<std::vector<bool>>);
  STATIC_REQUIRE(cc::lenient::reversible_container<minimal_reversible<iterator_category_forward>>);

  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<forward_iterators>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<reverse_iterator_of_const_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<const_reverse_iterator_of_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<rbegin_returns_const_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<const_rbegin_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<rend_returns_const_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<const_rend_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<crbegin_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<crend_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<non_const_crbegin_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<crbegin_non_const_only>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<non_const_crend_returns_reverse_iterator>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<minimal_reversible<crend_non_const_only>>);
}

TEST_CASE("the standard reversible containers")
{
  STATIC_REQUIRE(cc::reversible_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::reversible_container<std::vector<int>>);
  STATIC_REQUIRE(cc::reversible_container<std::deque<int>>);
  STATIC_REQUIRE(cc::reversible_container<std::list<int>>);
  STATIC_REQUIRE(cc::reversible_container<std::string>);
  STATIC_REQUIRE(cc::reversible_container<std::set<int>>);
  STATIC_REQUIRE(cc::reversible_container<std::multiset<int>>);
  STATIC_REQUIRE(cc::reversible_container<std::map<int, int>>);
  STATIC_REQUIRE(cc::reversible_container<std::multimap<int, int>>);
#ifdef __cpp_lib_inplace_vector
  STATIC_REQUIRE(cc::reversible_container<std::inplace_vector<int, 3>>);
#endif

  STATIC_REQUIRE(!cc::lenient::reversible_container<std::forward_list<int>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<std::unordered_set<int>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<std::unordered_multiset<int>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<std::unordered_map<int, int>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<std::unordered_multimap<int, int>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<std::stack<int>>);
  STATIC_REQUIRE(!cc::lenient::reversible_container<int>);
}

TEST_CASE("the strict reversible_container subsumes the lenient one")
{
  STATIC_REQUIRE(pick<minimal_reversible<>>() == 2);
  STATIC_REQUIRE(pick<std::vector<bool>>() == 1);
  STATIC_REQUIRE(pick<minimal_reversible<iterator_category_forward>>() == 1);
}
