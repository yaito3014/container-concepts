#include <yk/container_concepts.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <forward_list>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <version>

#ifdef __cpp_lib_flat_map
#  include <flat_map>
#endif
#ifdef __cpp_lib_flat_set
#  include <flat_set>
#endif

// Its own namespace keeps these test types apart from the ones of the other test files, which share the executable.
namespace yk_container_concepts_test::associative {

namespace cc = yk::container_concepts;

#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
constexpr bool cxx20_wording = false;
#else
constexpr bool cxx20_wording = true;
#endif

#ifdef __cpp_lib_containers_ranges
constexpr bool has_range_members = true;
#else
constexpr bool has_range_members = false;
#endif

// Each flaw changes one member of minimal_associative or one of its types. Each instantiation takes one flaw, since there
// are more than a 64-bit mask holds.
enum flaw : int {
  none,
  value_type_differs,
  node_key_differs,
  node_mapped_differs,
  node_allocator_differs,
  key_compare_not_ordering,
  value_compare_not_predicate,
  forward_iterators,
  bidirectional_concept_iterators,
  mutable_iterators,
  cpp17_only_iterators,
  prvalue_const_iterators,
  no_get_allocator,
  no_compare_constructor,
  compare_constructor_without_lvalue,
  compare_constructor_without_const,
  no_iterator_constructor,
  no_iterator_compare_constructor,
  iterator_compare_constructor_without_lvalue,
  iterator_compare_constructor_without_const,
  no_initializer_list_constructor,
  no_initializer_list_compare_constructor,
  initializer_list_compare_constructor_without_lvalue,
  initializer_list_compare_constructor_without_const,
  no_range_constructor,
  no_range_compare_constructor,
  range_compare_constructor_without_lvalue,
  range_compare_constructor_without_const,
  initializer_list_assignment_returns_void,
  key_comp_non_const_only,
  const_key_comp_returns_reference,
  non_const_key_comp_returns_reference,
  value_comp_non_const_only,
  const_value_comp_returns_reference,
  non_const_value_comp_returns_reference,
  emplace_lvalue_returns_void,
  emplace_const_lvalue_returns_void,
  emplace_const_rvalue_returns_void,
  emplace_rvalue_returns_void,
  emplace_without_lvalue,
  emplace_without_const_lvalue,
  emplace_without_const_rvalue,
  emplace_without_rvalue,
  emplace_hint_lvalue_returns_void,
  emplace_hint_const_lvalue_returns_void,
  emplace_hint_const_rvalue_returns_void,
  emplace_hint_rvalue_returns_void,
  emplace_hint_without_lvalue,
  emplace_hint_without_const_lvalue,
  emplace_hint_without_const_rvalue,
  emplace_hint_without_rvalue,
  insert_lvalue_returns_void,
  insert_const_lvalue_returns_void,
  insert_const_rvalue_returns_void,
  insert_rvalue_returns_void,
  insert_without_lvalue,
  insert_without_const_lvalue,
  insert_without_const_rvalue,
  insert_without_rvalue,
  hint_insert_lvalue_returns_void,
  hint_insert_const_lvalue_returns_void,
  hint_insert_const_rvalue_returns_void,
  hint_insert_rvalue_returns_void,
  hint_insert_without_lvalue,
  hint_insert_without_const_lvalue,
  hint_insert_without_const_rvalue,
  hint_insert_without_rvalue,
  iterator_insert_returns_bool,
  no_initializer_list_insert,
  initializer_list_insert_returns_bool,
  range_insert_returns_bool,
  node_insert_returns_bool,
  hint_node_insert_returns_bool,
  key_extract_returns_value,
  iterator_extract_returns_value,
  merge_returns_bool,
  key_erase_returns_iterator,
  const_iterator_erase_returns_void,
  iterator_erase_returns_void,
  range_erase_returns_void,
  clear_returns_bool,
  find_returns_const_iterator,
  const_find_returns_iterator,
  lower_bound_returns_const_iterator,
  const_lower_bound_returns_iterator,
  upper_bound_returns_const_iterator,
  const_upper_bound_returns_iterator,
  equal_range_returns_const_iterators,
  const_equal_range_returns_iterators,
  count_non_const_only,
  const_count_returns_int,
  non_const_count_returns_int,
  contains_non_const_only,
  const_contains_returns_int,
  non_const_contains_returns_int,
};

template<flaw F, flaw G, class R, class Otherwise>
using result_unless = std::conditional_t<F == G, Otherwise, R>;

struct unrelated {};

template<class V>
struct value_less {
  bool operator()(V const&, V const&) const;
};

template<class Mapped>
struct mapped_type_of {};

template<class Mapped>
  requires (!std::is_void_v<Mapped>)
struct mapped_type_of<Mapped> {
  using mapped_type = Mapped;
};

// The public nested types of the node-handle of [container.node.overview].
template<class Key, class Mapped, class Value, class Allocator>
struct node_handle {
  using value_type = Value;
  using allocator_type = Allocator;
};

template<class Key, class Mapped, class Value, class Allocator>
  requires (!std::is_void_v<Mapped>)
struct node_handle<Key, Mapped, Value, Allocator> {
  using key_type = Key;
  using mapped_type = Mapped;
  using allocator_type = Allocator;
};

// A std::bidirectional_iterator whose iterator_category declares only a forward iterator.
template<bool Const, class V>
struct bidirectional_concept_iterator {
  using iterator_category = std::forward_iterator_tag;
  using iterator_concept = std::bidirectional_iterator_tag;
  using value_type = V;
  using difference_type = std::ptrdiff_t;
  using pointer = std::conditional_t<Const, V const*, V*>;
  using reference = std::conditional_t<Const, V const&, V&>;

  reference operator*() const;
  bidirectional_concept_iterator& operator++();
  bidirectional_concept_iterator operator++(int);
  bidirectional_concept_iterator& operator--();
  bidirectional_concept_iterator operator--(int);
  bool operator==(bidirectional_concept_iterator const&) const;
  operator bidirectional_concept_iterator<true, V>() const
    requires (!Const);
};

// A Cpp17 bidirectional iterator that is not a std::bidirectional_iterator: [bidirectional.iterators] lets i++ and i-- return
// anything convertible to const X&, while std::bidirectional_iterator requires X.
template<bool Const, class V>
struct proxy_postfix_iterator {
  using iterator_category = std::bidirectional_iterator_tag;
  using value_type = V;
  using difference_type = std::ptrdiff_t;
  using pointer = std::conditional_t<Const, V const*, V*>;
  using reference = std::conditional_t<Const, V const&, V&>;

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
  operator proxy_postfix_iterator<true, V>() const
    requires (!Const);
};

// A constant std::bidirectional_iterator whose elements are prvalues, which no Cpp17 forward iterator yields.
template<class V>
struct prvalue_iterator {
  using iterator_concept = std::bidirectional_iterator_tag;
  using value_type = V;
  using difference_type = std::ptrdiff_t;

  prvalue_iterator();
  prvalue_iterator(typename std::list<V>::iterator);

  V operator*() const;
  prvalue_iterator& operator++();
  prvalue_iterator operator++(int);
  prvalue_iterator& operator--();
  prvalue_iterator operator--(int);
  bool operator==(prvalue_iterator const&) const;
};

// The iterators of minimal_associative, which are constant for a set.
template<class V, bool Map, flaw F>
struct iterators_for {
  using iterator = std::conditional_t<
      F == forward_iterators, std::conditional_t<Map, typename std::forward_list<V>::iterator, typename std::forward_list<V>::const_iterator>,
      std::conditional_t<
          F == bidirectional_concept_iterators, bidirectional_concept_iterator<!Map, V>,
          std::conditional_t<
              F == cpp17_only_iterators, proxy_postfix_iterator<!Map, V>,
              std::conditional_t<
                  Map || F == mutable_iterators || F == prvalue_const_iterators, typename std::list<V>::iterator, typename std::list<V>::const_iterator>>>>;
  using const_iterator = std::conditional_t<
      F == forward_iterators, typename std::forward_list<V>::const_iterator,
      std::conditional_t<
          F == bidirectional_concept_iterators, bidirectional_concept_iterator<true, V>,
          std::conditional_t<
              F == cpp17_only_iterators, proxy_postfix_iterator<true, V>,
              std::conditional_t<F == prvalue_const_iterators, prvalue_iterator<V>, typename std::list<V>::const_iterator>>>>;
};

// Meets the associative container requirements with as little as possible, unless F says otherwise: a map when Mapped is
// not void, a set otherwise, with unique keys when Unique is true and equivalent keys otherwise.
template<class Key, class Mapped, bool Unique, flaw F = none>
struct minimal_associative : mapped_type_of<Mapped> {
  static constexpr bool map = !std::is_void_v<Mapped>;

  using key_type = std::conditional_t<!map && F == value_type_differs, long, Key>;
  using value_type = std::conditional_t<map, std::conditional_t<F == value_type_differs, std::pair<Key, Mapped>, std::pair<Key const, Mapped>>, Key>;
  using reference = value_type&;
  using const_reference = value_type const&;
  using iterator = typename iterators_for<value_type, map, F>::iterator;
  using const_iterator = typename iterators_for<value_type, map, F>::const_iterator;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;
  using allocator_type = std::allocator<value_type>;
  using key_compare = std::conditional_t<F == key_compare_not_ordering, unrelated, std::less<key_type>>;
  using value_compare = std::conditional_t<F == value_compare_not_predicate, unrelated, value_less<value_type>>;
  using node_type = node_handle<
      std::conditional_t<F == node_key_differs, long, key_type>, std::conditional_t<F == node_mapped_differs, long, Mapped>,
      std::conditional_t<F == node_key_differs, long, value_type>, std::conditional_t<F == node_allocator_differs, std::allocator<long>, allocator_type>>;

  struct insert_return_type {};

  using emplace_result = std::conditional_t<Unique, std::pair<iterator, bool>, iterator>;

  minimal_associative();
  minimal_associative(minimal_associative const&);
  minimal_associative(minimal_associative&&);
  minimal_associative& operator=(minimal_associative const&);
  minimal_associative& operator=(minimal_associative&&);
  explicit minimal_associative(allocator_type const&);
  minimal_associative(minimal_associative const&, allocator_type const&);
  minimal_associative(minimal_associative&&, allocator_type const&);
  allocator_type get_allocator() const
    requires (F != no_get_allocator);

  explicit minimal_associative(key_compare const&)
    requires (F != no_compare_constructor && F != compare_constructor_without_const);
  minimal_associative(key_compare&)
    requires (F == compare_constructor_without_lvalue)
  = delete;
  explicit minimal_associative(key_compare&)
    requires (F == compare_constructor_without_const);

  template<class I>
  minimal_associative(I, I)
    requires (F != no_iterator_constructor);
  template<class I>
  minimal_associative(I, I, key_compare const&)
    requires (F != no_iterator_compare_constructor && F != iterator_compare_constructor_without_const);
  template<class I>
  minimal_associative(I, I, key_compare&)
    requires (F == iterator_compare_constructor_without_lvalue)
  = delete;
  template<class I>
  minimal_associative(I, I, key_compare&)
    requires (F == iterator_compare_constructor_without_const);

  minimal_associative(std::initializer_list<value_type>)
    requires (F != no_initializer_list_constructor);
  minimal_associative(std::initializer_list<value_type>, key_compare const&)
    requires (F != no_initializer_list_compare_constructor && F != initializer_list_compare_constructor_without_const);
  minimal_associative(std::initializer_list<value_type>, key_compare&)
    requires (F == initializer_list_compare_constructor_without_lvalue)
  = delete;
  minimal_associative(std::initializer_list<value_type>, key_compare&)
    requires (F == initializer_list_compare_constructor_without_const);

#ifdef __cpp_lib_containers_ranges
  template<class R>
  minimal_associative(std::from_range_t, R&&)
    requires (F != no_range_constructor);
  template<class R>
  minimal_associative(std::from_range_t, R&&, key_compare const&)
    requires (F != no_range_compare_constructor && F != range_compare_constructor_without_const);
  template<class R>
  minimal_associative(std::from_range_t, R&&, key_compare&)
    requires (F == range_compare_constructor_without_lvalue)
  = delete;
  template<class R>
  minimal_associative(std::from_range_t, R&&, key_compare&)
    requires (F == range_compare_constructor_without_const);
#endif

  result_unless<F, initializer_list_assignment_returns_void, minimal_associative&, void> operator=(std::initializer_list<value_type>);

  result_unless<F, const_key_comp_returns_reference, key_compare, key_compare const&> key_comp() const
    requires (F != key_comp_non_const_only);
  key_compare key_comp()
    requires (F == key_comp_non_const_only || F == const_key_comp_returns_reference);
  key_compare const& key_comp()
    requires (F == non_const_key_comp_returns_reference);
  result_unless<F, const_value_comp_returns_reference, value_compare, value_compare const&> value_comp() const
    requires (F != value_comp_non_const_only);
  value_compare value_comp()
    requires (F == value_comp_non_const_only || F == const_value_comp_returns_reference);
  value_compare const& value_comp()
    requires (F == non_const_value_comp_returns_reference);

  // Each operation on a value has one overload per argument form, which the flaws take away, narrow or give another result.

  using emplace_r = emplace_result;
  result_unless<F, emplace_const_lvalue_returns_void, emplace_r, void> emplace(value_type const&)
    requires (F != emplace_without_const_lvalue);
  emplace_r emplace(value_type&)
    requires (F == emplace_without_const_lvalue || F == emplace_const_lvalue_returns_void);
  emplace_r emplace(value_type const&&)
    requires (F == emplace_without_const_lvalue || F == emplace_const_lvalue_returns_void);
  emplace_r emplace(value_type&)
    requires (F == emplace_without_lvalue)
  = delete;
  void emplace(value_type&)
    requires (F == emplace_lvalue_returns_void);
  emplace_r emplace(value_type const&&)
    requires (F == emplace_without_const_rvalue)
  = delete;
  void emplace(value_type const&&)
    requires (F == emplace_const_rvalue_returns_void);
  result_unless<F, emplace_rvalue_returns_void, emplace_r, void> emplace(value_type&&)
    requires (F != emplace_without_rvalue);
  emplace_r emplace(value_type&&)
    requires (F == emplace_without_rvalue)
  = delete;

  using emplace_hint_r = iterator;
  result_unless<F, emplace_hint_const_lvalue_returns_void, emplace_hint_r, void> emplace_hint(const_iterator, value_type const&)
    requires (F != emplace_hint_without_const_lvalue);
  emplace_hint_r emplace_hint(const_iterator, value_type&)
    requires (F == emplace_hint_without_const_lvalue || F == emplace_hint_const_lvalue_returns_void);
  emplace_hint_r emplace_hint(const_iterator, value_type const&&)
    requires (F == emplace_hint_without_const_lvalue || F == emplace_hint_const_lvalue_returns_void);
  emplace_hint_r emplace_hint(const_iterator, value_type&)
    requires (F == emplace_hint_without_lvalue)
  = delete;
  void emplace_hint(const_iterator, value_type&)
    requires (F == emplace_hint_lvalue_returns_void);
  emplace_hint_r emplace_hint(const_iterator, value_type const&&)
    requires (F == emplace_hint_without_const_rvalue)
  = delete;
  void emplace_hint(const_iterator, value_type const&&)
    requires (F == emplace_hint_const_rvalue_returns_void);
  result_unless<F, emplace_hint_rvalue_returns_void, emplace_hint_r, void> emplace_hint(const_iterator, value_type&&)
    requires (F != emplace_hint_without_rvalue);
  emplace_hint_r emplace_hint(const_iterator, value_type&&)
    requires (F == emplace_hint_without_rvalue)
  = delete;

  using insert_r = emplace_result;
  result_unless<F, insert_const_lvalue_returns_void, insert_r, void> insert(value_type const&)
    requires (F != insert_without_const_lvalue);
  insert_r insert(value_type&)
    requires (F == insert_without_const_lvalue || F == insert_const_lvalue_returns_void);
  insert_r insert(value_type const&&)
    requires (F == insert_without_const_lvalue || F == insert_const_lvalue_returns_void);
  insert_r insert(value_type&)
    requires (F == insert_without_lvalue)
  = delete;
  void insert(value_type&)
    requires (F == insert_lvalue_returns_void);
  insert_r insert(value_type const&&)
    requires (F == insert_without_const_rvalue)
  = delete;
  void insert(value_type const&&)
    requires (F == insert_const_rvalue_returns_void);
  result_unless<F, insert_rvalue_returns_void, insert_r, void> insert(value_type&&)
    requires (F != insert_without_rvalue);
  insert_r insert(value_type&&)
    requires (F == insert_without_rvalue)
  = delete;

  using hint_insert_r = iterator;
  result_unless<F, hint_insert_const_lvalue_returns_void, hint_insert_r, void> insert(const_iterator, value_type const&)
    requires (F != hint_insert_without_const_lvalue);
  hint_insert_r insert(const_iterator, value_type&)
    requires (F == hint_insert_without_const_lvalue || F == hint_insert_const_lvalue_returns_void);
  hint_insert_r insert(const_iterator, value_type const&&)
    requires (F == hint_insert_without_const_lvalue || F == hint_insert_const_lvalue_returns_void);
  hint_insert_r insert(const_iterator, value_type&)
    requires (F == hint_insert_without_lvalue)
  = delete;
  void insert(const_iterator, value_type&)
    requires (F == hint_insert_lvalue_returns_void);
  hint_insert_r insert(const_iterator, value_type const&&)
    requires (F == hint_insert_without_const_rvalue)
  = delete;
  void insert(const_iterator, value_type const&&)
    requires (F == hint_insert_const_rvalue_returns_void);
  result_unless<F, hint_insert_rvalue_returns_void, hint_insert_r, void> insert(const_iterator, value_type&&)
    requires (F != hint_insert_without_rvalue);
  hint_insert_r insert(const_iterator, value_type&&)
    requires (F == hint_insert_without_rvalue)
  = delete;

  template<class I>
  result_unless<F, iterator_insert_returns_bool, void, bool> insert(I, I);
  result_unless<F, initializer_list_insert_returns_bool, void, bool> insert(std::initializer_list<value_type>)
    requires (F != no_initializer_list_insert);
#ifdef __cpp_lib_containers_ranges
  template<class R>
  result_unless<F, range_insert_returns_bool, void, bool> insert_range(R&&);
#endif

  result_unless<F, node_insert_returns_bool, std::conditional_t<Unique, insert_return_type, iterator>, bool> insert(node_type&&);
  result_unless<F, hint_node_insert_returns_bool, iterator, bool> insert(const_iterator, node_type&&);
  result_unless<F, key_extract_returns_value, node_type, value_type> extract(key_type const&);
  result_unless<F, iterator_extract_returns_value, node_type, value_type> extract(const_iterator);
  result_unless<F, merge_returns_bool, void, bool> merge(minimal_associative&);

  result_unless<F, key_erase_returns_iterator, size_type, iterator> erase(key_type const&);
  result_unless<F, const_iterator_erase_returns_void, iterator, void> erase(const_iterator);
  result_unless<F, iterator_erase_returns_void, iterator, void> erase(iterator)
    requires (!std::is_same_v<iterator, const_iterator>);
  result_unless<F, range_erase_returns_void, iterator, void> erase(const_iterator, const_iterator);
  result_unless<F, clear_returns_bool, void, bool> clear();

  result_unless<F, find_returns_const_iterator, iterator, const_iterator> find(key_type const&);
  result_unless<F, const_find_returns_iterator, const_iterator, iterator> find(key_type const&) const;
  result_unless<F, lower_bound_returns_const_iterator, iterator, const_iterator> lower_bound(key_type const&);
  result_unless<F, const_lower_bound_returns_iterator, const_iterator, iterator> lower_bound(key_type const&) const;
  result_unless<F, upper_bound_returns_const_iterator, iterator, const_iterator> upper_bound(key_type const&);
  result_unless<F, const_upper_bound_returns_iterator, const_iterator, iterator> upper_bound(key_type const&) const;
  result_unless<F, equal_range_returns_const_iterators, std::pair<iterator, iterator>, std::pair<const_iterator, const_iterator>> equal_range(key_type const&);
  result_unless<F, const_equal_range_returns_iterators, std::pair<const_iterator, const_iterator>, std::pair<iterator, iterator>> equal_range(
      key_type const&
  ) const;

  result_unless<F, const_count_returns_int, size_type, int> count(key_type const&) const
    requires (F != count_non_const_only);
  size_type count(key_type const&)
    requires (F == count_non_const_only || F == const_count_returns_int);
  int count(key_type const&)
    requires (F == non_const_count_returns_int);
  result_unless<F, const_contains_returns_int, bool, int> contains(key_type const&) const
    requires (F != contains_non_const_only);
  bool contains(key_type const&)
    requires (F == contains_non_const_only || F == const_contains_returns_int);
  int contains(key_type const&)
    requires (F == non_const_contains_returns_int);

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  const_iterator cbegin() const;
  const_iterator cend() const;

  size_type size() const;
  size_type max_size() const;
  bool empty() const;

  void swap(minimal_associative&);

  bool operator==(minimal_associative const&) const;
};

template<flaw F = none>
using minimal_map = minimal_associative<int, int, true, F>;

template<flaw F = none>
using minimal_multimap = minimal_associative<int, int, false, F>;

template<flaw F = none>
using minimal_set = minimal_associative<int, void, true, F>;

template<flaw F = none>
using minimal_multiset = minimal_associative<int, void, false, F>;

// Not assignable, so only its reference type tells whether an iterator to it is constant.
struct unassignable_key {
  int const id;
  int payload;

  friend bool operator<(unassignable_key const&, unassignable_key const&);
  friend bool operator==(unassignable_key const&, unassignable_key const&);
};

// X is still an allocator-aware container, so only the associative container requirements reject it.
template<class X>
constexpr bool rejected = cc::allocator_aware_container<X> && !cc::lenient::associative_container<X> && !cc::associative_container<X>;

template<cc::lenient::associative_container X>
constexpr int pick()
{
  return 1;
}

template<cc::associative_container X>
constexpr int pick()
{
  return 2;
}

template<cc::associative_container X>
constexpr int pick_keys()
{
  return 1;
}

template<cc::unique_key_associative_container X>
constexpr int pick_keys()
{
  return 2;
}

template<cc::equivalent_key_associative_container X>
constexpr int pick_keys()
{
  return 3;
}

template<cc::lenient::unique_key_associative_container X>
constexpr int pick_unique()
{
  return 1;
}

template<cc::unique_key_associative_container X>
constexpr int pick_unique()
{
  return 2;
}

template<cc::lenient::equivalent_key_associative_container X>
constexpr int pick_equivalent()
{
  return 1;
}

template<cc::equivalent_key_associative_container X>
constexpr int pick_equivalent()
{
  return 2;
}

}  // namespace yk_container_concepts_test::associative

using namespace yk_container_concepts_test::associative;

TEST_CASE("associative_container")
{
  STATIC_REQUIRE(cc::associative_container<minimal_set<>>);
  STATIC_REQUIRE(cc::associative_container<minimal_multiset<>>);
  STATIC_REQUIRE(cc::associative_container<minimal_map<>>);
  STATIC_REQUIRE(cc::associative_container<minimal_multimap<>>);

  STATIC_REQUIRE(cc::associative_container<minimal_map<>> == cc::strict::associative_container<minimal_map<>>);
}

TEST_CASE("associative_container: member types and iterators")
{
  STATIC_REQUIRE(rejected<minimal_set<value_type_differs>>);
  STATIC_REQUIRE(rejected<minimal_map<value_type_differs>>);
  STATIC_REQUIRE(rejected<minimal_set<node_key_differs>>);
  STATIC_REQUIRE(rejected<minimal_map<node_key_differs>>);
  STATIC_REQUIRE(rejected<minimal_map<node_mapped_differs>>);
  STATIC_REQUIRE(rejected<minimal_map<node_allocator_differs>>);
  STATIC_REQUIRE(rejected<minimal_map<key_compare_not_ordering>>);
  STATIC_REQUIRE(rejected<minimal_map<value_compare_not_predicate>>);
  STATIC_REQUIRE(rejected<minimal_map<forward_iterators>>);
  STATIC_REQUIRE(rejected<minimal_set<mutable_iterators>>);

  // The iterators of a set are constant iterators, whose reference type is const T& by [forward.iterators].
  STATIC_REQUIRE(cc::associative_container<minimal_associative<unassignable_key, void, true>>);
  STATIC_REQUIRE(cc::lenient::associative_container<minimal_associative<unassignable_key, void, true, mutable_iterators>>);
  STATIC_REQUIRE(!cc::associative_container<minimal_associative<unassignable_key, void, true, mutable_iterators>>);

  // A std::bidirectional_iterator whose iterator_category is a forward iterator's.
  STATIC_REQUIRE(cc::container<minimal_map<bidirectional_concept_iterators>>);
  STATIC_REQUIRE(cc::lenient::associative_container<minimal_map<bidirectional_concept_iterators>>);
  STATIC_REQUIRE(!cc::associative_container<minimal_map<bidirectional_concept_iterators>>);
  STATIC_REQUIRE(cc::lenient::associative_container<minimal_set<bidirectional_concept_iterators>>);

  STATIC_REQUIRE(cc::associative_container<minimal_map<cpp17_only_iterators>>);
  STATIC_REQUIRE(cc::associative_container<minimal_set<cpp17_only_iterators>>);

  // Its iterator is a Cpp17 bidirectional iterator, but only the lenient container requirements accept its const_iterator.
  STATIC_REQUIRE(!cc::container<minimal_map<prvalue_const_iterators>>);
  STATIC_REQUIRE(cc::lenient::associative_container<minimal_map<prvalue_const_iterators>>);
  STATIC_REQUIRE(!cc::associative_container<minimal_map<prvalue_const_iterators>>);

  // A container whose other members meet the associative container requirements, but which is not allocator-aware.
  STATIC_REQUIRE(cc::container<minimal_map<no_get_allocator>>);
  STATIC_REQUIRE(!cc::lenient::associative_container<minimal_map<no_get_allocator>>);
}

TEST_CASE("associative_container: constructors")
{
  STATIC_REQUIRE(rejected<minimal_map<no_compare_constructor>>);
  STATIC_REQUIRE(rejected<minimal_map<compare_constructor_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<compare_constructor_without_const>>);
  STATIC_REQUIRE(rejected<minimal_map<no_iterator_constructor>>);
  STATIC_REQUIRE(rejected<minimal_map<no_iterator_compare_constructor>>);
  STATIC_REQUIRE(rejected<minimal_map<iterator_compare_constructor_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<iterator_compare_constructor_without_const>>);
  STATIC_REQUIRE(rejected<minimal_map<no_initializer_list_constructor>>);
  STATIC_REQUIRE(rejected<minimal_map<no_initializer_list_compare_constructor>>);
  STATIC_REQUIRE(rejected<minimal_map<initializer_list_compare_constructor_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<initializer_list_compare_constructor_without_const>>);
  STATIC_REQUIRE(rejected<minimal_map<no_range_constructor>> == has_range_members);
  STATIC_REQUIRE(rejected<minimal_map<no_range_compare_constructor>> == has_range_members);
  STATIC_REQUIRE(rejected<minimal_map<range_compare_constructor_without_lvalue>> == has_range_members);
  STATIC_REQUIRE(rejected<minimal_map<range_compare_constructor_without_const>> == has_range_members);
}

TEST_CASE("associative_container: operations")
{
  STATIC_REQUIRE(rejected<minimal_map<initializer_list_assignment_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<key_comp_non_const_only>>);
  STATIC_REQUIRE(rejected<minimal_map<const_key_comp_returns_reference>>);
  STATIC_REQUIRE(rejected<minimal_map<non_const_key_comp_returns_reference>>);
  STATIC_REQUIRE(rejected<minimal_map<value_comp_non_const_only>>);
  STATIC_REQUIRE(rejected<minimal_map<const_value_comp_returns_reference>>);
  STATIC_REQUIRE(rejected<minimal_map<non_const_value_comp_returns_reference>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_const_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_const_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_without_const_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_without_const_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_hint_without_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_const_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_const_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_without_const_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_without_const_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<hint_insert_without_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<iterator_insert_returns_bool>>);
  STATIC_REQUIRE(rejected<minimal_map<no_initializer_list_insert>>);
  // C++20 states the result of a.insert(il) as void; C++23 defines it as equivalent to a.insert(il.begin(), il.end()).
  STATIC_REQUIRE(rejected<minimal_map<initializer_list_insert_returns_bool>> == cxx20_wording);
  STATIC_REQUIRE(rejected<minimal_map<range_insert_returns_bool>> == has_range_members);
  STATIC_REQUIRE(rejected<minimal_map<hint_node_insert_returns_bool>>);
  STATIC_REQUIRE(rejected<minimal_map<key_extract_returns_value>>);
  STATIC_REQUIRE(rejected<minimal_map<iterator_extract_returns_value>>);
  STATIC_REQUIRE(rejected<minimal_map<merge_returns_bool>>);
  STATIC_REQUIRE(rejected<minimal_map<key_erase_returns_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<const_iterator_erase_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<iterator_erase_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<range_erase_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<clear_returns_bool>>);
  STATIC_REQUIRE(rejected<minimal_map<find_returns_const_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<const_find_returns_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<lower_bound_returns_const_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<const_lower_bound_returns_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<upper_bound_returns_const_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<const_upper_bound_returns_iterator>>);
  STATIC_REQUIRE(rejected<minimal_map<equal_range_returns_const_iterators>>);
  STATIC_REQUIRE(rejected<minimal_map<const_equal_range_returns_iterators>>);
  STATIC_REQUIRE(rejected<minimal_map<count_non_const_only>>);
  STATIC_REQUIRE(rejected<minimal_map<const_count_returns_int>>);
  STATIC_REQUIRE(rejected<minimal_map<non_const_count_returns_int>>);
  STATIC_REQUIRE(rejected<minimal_map<contains_non_const_only>>);
  STATIC_REQUIRE(rejected<minimal_map<const_contains_returns_int>>);
  STATIC_REQUIRE(rejected<minimal_map<non_const_contains_returns_int>>);
}

TEST_CASE("associative_container: the operations whose results depend on the kind of keys")
{
  STATIC_REQUIRE(rejected<minimal_map<emplace_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_const_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_const_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_without_const_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_without_const_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<emplace_without_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_const_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_const_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_without_const_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_without_const_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<insert_without_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_map<node_insert_returns_bool>>);

  STATIC_REQUIRE(rejected<minimal_multimap<emplace_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_const_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_const_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_without_const_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_without_const_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<emplace_without_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_const_lvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_const_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_rvalue_returns_void>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_without_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_without_const_lvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_without_const_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<insert_without_rvalue>>);
  STATIC_REQUIRE(rejected<minimal_multimap<node_insert_returns_bool>>);
}

TEST_CASE("the standard associative containers")
{
  STATIC_REQUIRE(cc::associative_container<std::set<int>>);
  STATIC_REQUIRE(cc::associative_container<std::multiset<int>>);
  STATIC_REQUIRE(cc::associative_container<std::map<int, int>>);
  STATIC_REQUIRE(cc::associative_container<std::multimap<int, int>>);

  STATIC_REQUIRE(!cc::lenient::associative_container<std::unordered_set<int>>);
  STATIC_REQUIRE(!cc::lenient::associative_container<std::unordered_map<int, int>>);
  STATIC_REQUIRE(!cc::lenient::associative_container<std::vector<int>>);
  STATIC_REQUIRE(!cc::lenient::associative_container<int>);

  // [flat.set.overview] and [flat.map.overview] exempt the flat containers from the node handle requirements, and they are not
  // allocator-aware.
#ifdef __cpp_lib_flat_set
  STATIC_REQUIRE(!cc::lenient::associative_container<std::flat_set<int>>);
  STATIC_REQUIRE(!cc::lenient::associative_container<std::flat_multiset<int>>);
#endif
#ifdef __cpp_lib_flat_map
  STATIC_REQUIRE(!cc::lenient::associative_container<std::flat_map<int, int>>);
  STATIC_REQUIRE(!cc::lenient::associative_container<std::flat_multimap<int, int>>);
#endif
}

TEST_CASE("the strict associative_container subsumes the lenient one")
{
  STATIC_REQUIRE(pick<minimal_map<>>() == 2);
  STATIC_REQUIRE(pick<minimal_map<bidirectional_concept_iterators>>() == 1);
}

TEST_CASE("unique_key_associative_container and equivalent_key_associative_container")
{
  STATIC_REQUIRE(cc::unique_key_associative_container<minimal_set<>>);
  STATIC_REQUIRE(cc::unique_key_associative_container<minimal_map<>>);
  STATIC_REQUIRE(!cc::lenient::unique_key_associative_container<minimal_multiset<>>);
  STATIC_REQUIRE(!cc::lenient::unique_key_associative_container<minimal_multimap<>>);

  STATIC_REQUIRE(cc::equivalent_key_associative_container<minimal_multiset<>>);
  STATIC_REQUIRE(cc::equivalent_key_associative_container<minimal_multimap<>>);
  STATIC_REQUIRE(!cc::lenient::equivalent_key_associative_container<minimal_set<>>);
  STATIC_REQUIRE(!cc::lenient::equivalent_key_associative_container<minimal_map<>>);

  // Each needs the rest of the associative container requirements too.
  STATIC_REQUIRE(!cc::lenient::unique_key_associative_container<minimal_map<clear_returns_bool>>);
  STATIC_REQUIRE(!cc::lenient::equivalent_key_associative_container<minimal_multimap<clear_returns_bool>>);

  STATIC_REQUIRE(cc::lenient::unique_key_associative_container<minimal_map<bidirectional_concept_iterators>>);
  STATIC_REQUIRE(!cc::unique_key_associative_container<minimal_map<bidirectional_concept_iterators>>);
  STATIC_REQUIRE(cc::lenient::equivalent_key_associative_container<minimal_multimap<bidirectional_concept_iterators>>);
  STATIC_REQUIRE(!cc::equivalent_key_associative_container<minimal_multimap<bidirectional_concept_iterators>>);

  STATIC_REQUIRE(cc::unique_key_associative_container<minimal_map<>> == cc::strict::unique_key_associative_container<minimal_map<>>);
  STATIC_REQUIRE(cc::equivalent_key_associative_container<minimal_multimap<>> == cc::strict::equivalent_key_associative_container<minimal_multimap<>>);
}

TEST_CASE("the standard associative containers and the kinds of keys")
{
  STATIC_REQUIRE(cc::unique_key_associative_container<std::set<int>>);
  STATIC_REQUIRE(cc::unique_key_associative_container<std::map<int, int>>);
  STATIC_REQUIRE(!cc::lenient::unique_key_associative_container<std::multiset<int>>);
  STATIC_REQUIRE(!cc::lenient::unique_key_associative_container<std::multimap<int, int>>);

  STATIC_REQUIRE(cc::equivalent_key_associative_container<std::multiset<int>>);
  STATIC_REQUIRE(cc::equivalent_key_associative_container<std::multimap<int, int>>);
  STATIC_REQUIRE(!cc::lenient::equivalent_key_associative_container<std::set<int>>);
  STATIC_REQUIRE(!cc::lenient::equivalent_key_associative_container<std::map<int, int>>);
}

TEST_CASE("the kinds of keys refine associative_container")
{
  STATIC_REQUIRE(pick_keys<std::set<int>>() == 2);
  STATIC_REQUIRE(pick_keys<std::multimap<int, int>>() == 3);

  STATIC_REQUIRE(pick_unique<minimal_map<>>() == 2);
  STATIC_REQUIRE(pick_unique<minimal_map<bidirectional_concept_iterators>>() == 1);
  STATIC_REQUIRE(pick_equivalent<minimal_multimap<>>() == 2);
  STATIC_REQUIRE(pick_equivalent<minimal_multimap<bidirectional_concept_iterators>>() == 1);
}
