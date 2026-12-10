#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <forward_list>
#include <iterator>
#include <list>
#include <vector>

namespace yk_container_concepts_test {

namespace cc = yk::container_concepts;

// Meets the forward iterator syntax but declares itself an input iterator, as std::istream_iterator does.
struct declared_input_iterator {
  using iterator_category = std::input_iterator_tag;
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = int const*;
  using reference = int const&;

  int const& operator*() const;
  declared_input_iterator& operator++();
  declared_input_iterator operator++(int);
  friend bool operator==(declared_input_iterator, declared_input_iterator);
};

}  // namespace yk_container_concepts_test

using namespace yk_container_concepts_test;

TEST_CASE("cpp17 iterator concepts follow the categories of the standard iterators")
{
  STATIC_REQUIRE(cc::cpp17_random_access_iterator<int*>);
  STATIC_REQUIRE(cc::cpp17_random_access_iterator<int const*>);
  STATIC_REQUIRE(cc::cpp17_random_access_iterator<std::vector<int>::iterator>);

  STATIC_REQUIRE(cc::cpp17_bidirectional_iterator<std::list<int>::iterator>);
  STATIC_REQUIRE(!cc::cpp17_random_access_iterator<std::list<int>::iterator>);

  STATIC_REQUIRE(cc::cpp17_forward_iterator<std::forward_list<int>::iterator>);
  STATIC_REQUIRE(!cc::cpp17_bidirectional_iterator<std::forward_list<int>::iterator>);

  STATIC_REQUIRE(cc::cpp17_input_iterator<std::istream_iterator<int>>);
  STATIC_REQUIRE(!cc::cpp17_forward_iterator<std::istream_iterator<int>>);

  STATIC_REQUIRE(cc::cpp17_iterator<std::ostream_iterator<int>>);
  STATIC_REQUIRE(!cc::cpp17_input_iterator<std::ostream_iterator<int>>);

  STATIC_REQUIRE(!cc::cpp17_iterator<int>);
}

TEST_CASE("cpp17 iterator concepts take the declared category, not only the syntax")
{
  STATIC_REQUIRE(cc::cpp17_input_iterator<declared_input_iterator>);
  STATIC_REQUIRE(!cc::cpp17_forward_iterator<declared_input_iterator>);
}

TEST_CASE("cpp17_forward_iterator rejects proxy references")
{
  STATIC_REQUIRE(cc::cpp17_input_iterator<std::vector<bool>::iterator>);
  STATIC_REQUIRE(!cc::cpp17_forward_iterator<std::vector<bool>::iterator>);
}

TEST_CASE("qualifies_as_input_iterator")
{
  STATIC_REQUIRE(cc::qualifies_as_input_iterator<int*>);
  STATIC_REQUIRE(cc::qualifies_as_input_iterator<std::istream_iterator<int>>);
  STATIC_REQUIRE(cc::qualifies_as_input_iterator<declared_input_iterator>);

  // [container.reqmts]: as a minimum, integral types do not qualify.
  STATIC_REQUIRE(!cc::qualifies_as_input_iterator<int>);
  STATIC_REQUIRE(!cc::qualifies_as_input_iterator<std::size_t>);

  STATIC_REQUIRE(!cc::qualifies_as_input_iterator<std::ostream_iterator<int>>);
}
