#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <compare>
#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <string>
#include <type_traits>
#include <vector>
#include <version>

#ifdef __cpp_lib_inplace_vector
#  include <inplace_vector>
#endif

// Its own namespace keeps these test types apart from the ones of the other test files, which share the executable.
namespace yk_container_concepts_test::contiguous {

namespace cc = yk::container_concepts;

// A random access iterator over int whose iterator_category and iterator_concept are Category and Concept.
template<bool Const, class Category, class Concept>
struct wrapped_pointer {
  using iterator_category = Category;
  using iterator_concept = Concept;
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = std::conditional_t<Const, int const*, int*>;
  using reference = std::conditional_t<Const, int const&, int&>;

  pointer p_;

  reference operator*() const { return *p_; }
  pointer operator->() const { return p_; }
  reference operator[](difference_type n) const { return p_[n]; }
  wrapped_pointer& operator++() { return *this; }
  wrapped_pointer operator++(int) { return *this; }
  wrapped_pointer& operator--() { return *this; }
  wrapped_pointer operator--(int) { return *this; }
  wrapped_pointer& operator+=(difference_type) { return *this; }
  wrapped_pointer& operator-=(difference_type) { return *this; }
  friend wrapped_pointer operator+(wrapped_pointer i, difference_type) { return i; }
  friend wrapped_pointer operator+(difference_type, wrapped_pointer i) { return i; }
  friend wrapped_pointer operator-(wrapped_pointer i, difference_type) { return i; }
  friend difference_type operator-(wrapped_pointer, wrapped_pointer) { return 0; }
  friend bool operator==(wrapped_pointer, wrapped_pointer) { return true; }
  friend std::strong_ordering operator<=>(wrapped_pointer, wrapped_pointer) { return std::strong_ordering::equal; }

  template<class C, class K>
  operator wrapped_pointer<true, C, K>() const
    requires (!Const)
  {
    return {p_};
  }
};

// Each flaw changes the category or the concept of one iterator type of minimal_contiguous.
enum flaw : unsigned long long {
  iterator_not_contiguous = 1ull << 0,
  const_iterator_not_contiguous = 1ull << 1,
  iterator_category_bidirectional = 1ull << 2,
  const_iterator_category_bidirectional = 1ull << 3,
};

constexpr bool has(unsigned long long flaws, flaw f) { return (flaws & f) != 0; }

template<bool Const, unsigned long long Flaws, flaw NotContiguous, flaw Bidirectional>
using iterator_for = wrapped_pointer<
    Const, std::conditional_t<has(Flaws, Bidirectional), std::bidirectional_iterator_tag, std::random_access_iterator_tag>,
    std::conditional_t<has(Flaws, NotContiguous), std::random_access_iterator_tag, std::contiguous_iterator_tag>>;

// Meets the contiguous container requirements with as little as possible, unless Flaws says otherwise.
template<unsigned long long Flaws = 0>
struct minimal_contiguous {
  using value_type = int;
  using reference = int&;
  using const_reference = int const&;
  using iterator = iterator_for<false, Flaws, iterator_not_contiguous, iterator_category_bidirectional>;
  using const_iterator = iterator_for<true, Flaws, const_iterator_not_contiguous, const_iterator_category_bidirectional>;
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

  void swap(minimal_contiguous&);

  bool operator==(minimal_contiguous const&) const;
};

template<cc::lenient::contiguous_container X>
constexpr int pick()
{
  return 1;
}

template<cc::contiguous_container X>
constexpr int pick()
{
  return 2;
}

}  // namespace yk_container_concepts_test::contiguous

using namespace yk_container_concepts_test::contiguous;

TEST_CASE("contiguous_container")
{
  STATIC_REQUIRE(cc::contiguous_container<minimal_contiguous<>>);

  // Each flawed variant is still a container, so only the contiguous container requirements reject it.
  STATIC_REQUIRE(cc::container<minimal_contiguous<iterator_not_contiguous>>);
  STATIC_REQUIRE(!cc::contiguous_container<minimal_contiguous<iterator_not_contiguous>>);
  STATIC_REQUIRE(cc::container<minimal_contiguous<const_iterator_not_contiguous>>);
  STATIC_REQUIRE(!cc::contiguous_container<minimal_contiguous<const_iterator_not_contiguous>>);
  STATIC_REQUIRE(cc::container<minimal_contiguous<iterator_category_bidirectional>>);
  STATIC_REQUIRE(!cc::contiguous_container<minimal_contiguous<iterator_category_bidirectional>>);
  STATIC_REQUIRE(cc::container<minimal_contiguous<const_iterator_category_bidirectional>>);
  STATIC_REQUIRE(!cc::contiguous_container<minimal_contiguous<const_iterator_category_bidirectional>>);

  STATIC_REQUIRE(cc::contiguous_container<minimal_contiguous<>> == cc::strict::contiguous_container<minimal_contiguous<>>);
}

TEST_CASE("lenient::contiguous_container")
{
  STATIC_REQUIRE(cc::lenient::contiguous_container<minimal_contiguous<>>);

  // A std::contiguous_iterator whose iterator_category is below Cpp17RandomAccessIterator.
  STATIC_REQUIRE(cc::lenient::contiguous_container<minimal_contiguous<iterator_category_bidirectional>>);
  STATIC_REQUIRE(cc::lenient::contiguous_container<minimal_contiguous<const_iterator_category_bidirectional>>);

  STATIC_REQUIRE(!cc::lenient::contiguous_container<minimal_contiguous<iterator_not_contiguous>>);
  STATIC_REQUIRE(!cc::lenient::contiguous_container<minimal_contiguous<const_iterator_not_contiguous>>);
}

TEST_CASE("the standard contiguous containers")
{
  STATIC_REQUIRE(cc::contiguous_container<std::array<int, 3>>);
  STATIC_REQUIRE(cc::contiguous_container<std::array<int, 0>>);
  STATIC_REQUIRE(cc::contiguous_container<std::vector<int>>);
  STATIC_REQUIRE(cc::contiguous_container<std::string>);
#ifdef __cpp_lib_inplace_vector
  STATIC_REQUIRE(cc::contiguous_container<std::inplace_vector<int, 3>>);
#endif

  STATIC_REQUIRE(!cc::lenient::contiguous_container<std::deque<int>>);
  STATIC_REQUIRE(!cc::lenient::contiguous_container<std::list<int>>);
  STATIC_REQUIRE(!cc::lenient::contiguous_container<std::vector<bool>>);
  STATIC_REQUIRE(!cc::lenient::contiguous_container<int*>);
}

TEST_CASE("the strict contiguous_container subsumes the lenient one")
{
  STATIC_REQUIRE(pick<minimal_contiguous<>>() == 2);
  STATIC_REQUIRE(pick<minimal_contiguous<iterator_category_bidirectional>>() == 1);
}
