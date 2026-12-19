#ifndef YK_CONTAINER_CONCEPTS_HPP
#define YK_CONTAINER_CONCEPTS_HPP

#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <ranges>
#include <type_traits>
#include <utility>
#include <version>

// The standard in use. MSVC keeps __cplusplus at 199711L unless /Zc:__cplusplus is given, so it is read from _MSVC_LANG there.
#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
#  define YK_CONTAINER_CONCEPTS_CPLUSPLUS _MSVC_LANG
#else
#  define YK_CONTAINER_CONCEPTS_CPLUSPLUS __cplusplus
#endif

namespace yk::container_concepts {

namespace detail {

template<class T>
using with_reference = T&;

template<class T>
concept can_reference = requires { typename with_reference<T>; };

// The exposition-only cpp17-*-iterator concepts of [iterator.traits]. They check only the syntax, which
// std::istream_iterator also meets for a forward iterator.

template<class I>
concept cpp17_iterator_syntax = requires(I i) {
  { *i } -> can_reference;
  { ++i } -> std::same_as<I&>;
  { *i++ } -> can_reference;
} && std::copyable<I>;

template<class I>
concept cpp17_input_iterator_syntax = cpp17_iterator_syntax<I> && std::equality_comparable<I> && requires(I i) {
  typename std::incrementable_traits<I>::difference_type;
  typename std::indirectly_readable_traits<I>::value_type;
  typename std::common_reference_t<std::iter_reference_t<I>&&, typename std::indirectly_readable_traits<I>::value_type&>;
  typename std::common_reference_t<decltype(*i++)&&, typename std::indirectly_readable_traits<I>::value_type&>;
  requires std::signed_integral<typename std::incrementable_traits<I>::difference_type>;
};

template<class I>
concept cpp17_forward_iterator_syntax =
    cpp17_input_iterator_syntax<I> && std::constructible_from<I> && std::is_reference_v<std::iter_reference_t<I>>
    && std::same_as<std::remove_cvref_t<std::iter_reference_t<I>>, typename std::indirectly_readable_traits<I>::value_type> && requires(I i) {
         { i++ } -> std::convertible_to<I const&>;
         { *i++ } -> std::same_as<std::iter_reference_t<I>>;
       };

template<class I>
concept cpp17_bidirectional_iterator_syntax = cpp17_forward_iterator_syntax<I> && requires(I i) {
  { --i } -> std::same_as<I&>;
  { i-- } -> std::convertible_to<I const&>;
  { *i-- } -> std::same_as<std::iter_reference_t<I>>;
};

template<class I>
concept cpp17_random_access_iterator_syntax =
    cpp17_bidirectional_iterator_syntax<I> && std::totally_ordered<I> && requires(I i, typename std::incrementable_traits<I>::difference_type n) {
      { i += n } -> std::same_as<I&>;
      { i -= n } -> std::same_as<I&>;
      { i + n } -> std::same_as<I>;
      { n + i } -> std::same_as<I>;
      { i - n } -> std::same_as<I>;
      { i - i } -> std::same_as<decltype(n)>;
      { i[n] } -> std::convertible_to<std::iter_reference_t<I>>;
    };

template<class I, class Tag>
concept declares_iterator_category =
    requires { typename std::iterator_traits<I>::iterator_category; } && std::derived_from<typename std::iterator_traits<I>::iterator_category, Tag>;

}  // namespace detail

// The Cpp17 iterator requirements, as far as syntax can tell. [iterator.traits] requires iterator_traits<I>::iterator_category
// to be the iterator's category, so the category declared there is checked along with the syntax.

template<class I>
concept cpp17_iterator = detail::cpp17_iterator_syntax<I> && requires { typename std::iterator_traits<I>::iterator_category; };

template<class I>
concept cpp17_input_iterator = cpp17_iterator<I> && detail::cpp17_input_iterator_syntax<I> && detail::declares_iterator_category<I, std::input_iterator_tag>;

template<class I>
concept cpp17_forward_iterator =
    cpp17_input_iterator<I> && detail::cpp17_forward_iterator_syntax<I> && detail::declares_iterator_category<I, std::forward_iterator_tag>;

template<class I>
concept cpp17_bidirectional_iterator =
    cpp17_forward_iterator<I> && detail::cpp17_bidirectional_iterator_syntax<I> && detail::declares_iterator_category<I, std::bidirectional_iterator_tag>;

template<class I>
concept cpp17_random_access_iterator =
    cpp17_bidirectional_iterator<I> && detail::cpp17_random_access_iterator_syntax<I> && detail::declares_iterator_category<I, std::random_access_iterator_tag>;

// [container.reqmts] leaves unspecified what qualifies as an input iterator, beyond excluding integral types. Here it is
// a type whose iterator_traits declare an input iterator category.
template<class I>
concept qualifies_as_input_iterator = detail::declares_iterator_category<I, std::input_iterator_tag>;

namespace detail {

// C++20 states these results as "convertible to bool"; C++23 states them as bool.
template<class B>
concept boolean_result =
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
    std::same_as<B, bool>;
#else
    std::convertible_to<B, bool>;
#endif

// [basic.fundamental]: bool and the character types are integral types, but neither signed nor unsigned integer types.
template<class T>
concept character_type = std::same_as<std::remove_cv_t<T>, char> || std::same_as<std::remove_cv_t<T>, wchar_t>
#ifdef __cpp_char8_t
                         || std::same_as<std::remove_cv_t<T>, char8_t>
#endif
                         || std::same_as<std::remove_cv_t<T>, char16_t> || std::same_as<std::remove_cv_t<T>, char32_t>;

template<class T>
concept signed_integer_type = std::signed_integral<T> && !character_type<T>;

template<class T>
concept unsigned_integer_type = std::unsigned_integral<T> && !character_type<T> && !std::same_as<std::remove_cv_t<T>, bool>;

}  // namespace detail

// The building blocks of [container.reqmts] that do not depend on how iterators and references are checked. A type can
// meet one without being a container.

// c.size() and c.empty().
template<class X>
concept sized_container = requires(X& a, X const& c) {
  typename X::size_type;
  { a.size() } -> std::same_as<typename X::size_type>;
  { c.size() } -> std::same_as<typename X::size_type>;
  { a.empty() } -> detail::boolean_result;
  { c.empty() } -> detail::boolean_result;
};

// c.max_size().
template<class X>
concept max_sized_container = requires(X& a, X const& c) {
  typename X::size_type;
  { a.max_size() } -> std::same_as<typename X::size_type>;
  { c.max_size() } -> std::same_as<typename X::size_type>;
};

// Construction, assignment and destruction: X u;, X u = X();, X u(v);, X u = v;, X u(rv);, X u = rv;, t = v, t = rv and
// a.~X(), where v is a possibly const lvalue or a const rvalue.
template<class X>
concept semiregular_container = requires(X& t, X& s, X const& v) {
  requires std::is_destructible_v<X>;
  ::new X;
  X();
  requires std::is_constructible_v<X, X&> && std::is_convertible_v<X&, X>;
  requires std::is_constructible_v<X, X const&> && std::is_convertible_v<X const&, X>;
  requires std::is_constructible_v<X, X const> && std::is_convertible_v<X const, X>;
  requires std::is_constructible_v<X, X> && std::is_convertible_v<X, X>;
  { t = s } -> std::same_as<X&>;
  { t = v } -> std::same_as<X&>;
  { t = std::move(v) } -> std::same_as<X&>;
  { t = std::move(s) } -> std::same_as<X&>;
};

// c == b and c != b, where b and c are possibly const.
template<class X>
concept equality_comparable_container = requires(X& a, X const& c) {
  { a == a } -> detail::boolean_result;
  { a == c } -> detail::boolean_result;
  { c == a } -> detail::boolean_result;
  { c == c } -> detail::boolean_result;
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
  a != a;
  a != c;
  c != a;
  c != c;
#else
  { a != a } -> std::convertible_to<bool>;
  { a != c } -> std::convertible_to<bool>;
  { c != a } -> std::convertible_to<bool>;
  { c != c } -> std::convertible_to<bool>;
#endif
};

namespace detail::swap_lookup {

// swap(t, s) is looked up as [swappable.requirements] specifies, with std::swap visible.
using std::swap;

template<class X>
concept swap_is_valid = requires(X& t, X& s) { swap(t, s); };

template<class X>
concept swap_is_void = requires(X& t, X& s) {
  { swap(t, s) } -> std::same_as<void>;
};

}  // namespace detail::swap_lookup

// t.swap(s) and swap(t, s).
template<class X>
concept swappable_container =
    requires(X& t, X& s) {
      { t.swap(s) } -> std::same_as<void>;
    }
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
    && detail::swap_lookup::swap_is_valid<X>;
#else
    && detail::swap_lookup::swap_is_void<X>;
#endif

namespace detail {

// The member types and iteration of [container.reqmts], apart from the iterator categories and the reference types.
template<class X>
concept container_iteration_common =
    requires {
      typename X::value_type;
      typename X::reference;
      typename X::const_reference;
      typename X::iterator;
      typename X::const_iterator;
      typename X::difference_type;
      typename X::size_type;
    } && signed_integer_type<typename X::difference_type> && unsigned_integer_type<typename X::size_type>
    && requires { requires std::cmp_greater_equal(std::numeric_limits<typename X::size_type>::max(), std::numeric_limits<typename X::difference_type>::max()); }
    && std::same_as<typename X::difference_type, std::iter_difference_t<typename X::iterator>>
    && std::same_as<typename X::difference_type, std::iter_difference_t<typename X::const_iterator>>
    && std::convertible_to<typename X::iterator, typename X::const_iterator> && requires(X& a, X const& c) {
         { a.begin() } -> std::same_as<typename X::iterator>;
         { a.end() } -> std::same_as<typename X::iterator>;
         { c.begin() } -> std::same_as<typename X::const_iterator>;
         { c.end() } -> std::same_as<typename X::const_iterator>;
         { a.cbegin() } -> std::same_as<typename X::const_iterator>;
         { a.cend() } -> std::same_as<typename X::const_iterator>;
         { c.cbegin() } -> std::same_as<typename X::const_iterator>;
         { c.cend() } -> std::same_as<typename X::const_iterator>;
       } && requires(typename X::iterator i, typename X::const_iterator j) {
         // Either operand of an iterator comparison may be a const_iterator.
         { i == j } -> std::convertible_to<bool>;
         { j == i } -> std::convertible_to<bool>;
         static_cast<bool>(i != j);
         static_cast<bool>(j != i);
       };

// i <=> j and the mixed iterator and const_iterator forms of <, <=, >, >=, <=> and -, required of random access iterators.
template<class X>
concept random_access_iterator_comparisons = requires(typename X::iterator i, typename X::const_iterator j) {
  { i <=> i } -> std::same_as<std::strong_ordering>;
  { i <=> j } -> std::same_as<std::strong_ordering>;
  { j <=> i } -> std::same_as<std::strong_ordering>;
  { j <=> j } -> std::same_as<std::strong_ordering>;
  static_cast<bool>(i < j);
  static_cast<bool>(j < i);
  static_cast<bool>(i <= j);
  static_cast<bool>(j <= i);
  static_cast<bool>(i > j);
  static_cast<bool>(j > i);
  static_cast<bool>(i >= j);
  static_cast<bool>(j >= i);
  { i - j } -> std::same_as<typename X::difference_type>;
  { j - i } -> std::same_as<typename X::difference_type>;
};

template<class X>
concept strict_iteration_requirements =
    std::same_as<typename X::reference, typename X::value_type&> && std::same_as<typename X::const_reference, typename X::value_type const&>
    && cpp17_forward_iterator<typename X::iterator> && std::same_as<std::iter_value_t<typename X::iterator>, typename X::value_type>
    && cpp17_forward_iterator<typename X::const_iterator>
    && std::same_as<std::iter_value_t<typename X::const_iterator>, typename X::value_type>
    // [forward.iterators]: the reference type of a constant iterator is const T&.
    && std::same_as<std::iter_reference_t<typename X::const_iterator>, typename X::value_type const&>
    && (!cpp17_random_access_iterator<typename X::iterator> || random_access_iterator_comparisons<X>);

// The C++20 iterator concepts in place of the Cpp17 ones, so that iterators may yield proxy references, which reference
// and const_reference may then be.
template<class X>
concept relaxed_iteration_requirements =
    (std::same_as<typename X::reference, typename X::value_type&> || std::same_as<typename X::reference, std::iter_reference_t<typename X::iterator>>)
    && (std::same_as<typename X::const_reference, typename X::value_type const&>
        || std::same_as<typename X::const_reference, std::iter_reference_t<typename X::const_iterator>>)
    && std::forward_iterator<typename X::iterator> && std::same_as<std::iter_value_t<typename X::iterator>, typename X::value_type>
    && std::forward_iterator<typename X::const_iterator> && std::same_as<std::iter_value_t<typename X::const_iterator>, typename X::value_type>
    && !std::indirectly_writable<typename X::const_iterator, typename X::value_type const&>
    && !std::indirectly_writable<typename X::const_iterator, typename X::value_type&&>
    && (!std::random_access_iterator<typename X::iterator> || random_access_iterator_comparisons<X>);

// Each is a single atomic constraint, so that the strict concepts subsume the lenient ones without expanding their
// disjunction into every combination of the constraints on both sides.

template<class X>
concept strict_iteration = requires { requires strict_iteration_requirements<X>; };

template<class X>
concept relaxed_iteration = requires { requires relaxed_iteration_requirements<X>; };

}  // namespace detail

// The concepts below accept proxy references, with the C++20 iterator concepts in place of the Cpp17 ones; whatever meets
// the strict counterpart meets these too.
namespace lenient {

template<class X>
concept iterable_container = detail::container_iteration_common<X> && (detail::strict_iteration<X> || detail::relaxed_iteration<X>);

template<class X>
concept container = iterable_container<X> && semiregular_container<X> && equality_comparable_container<X> && swappable_container<X> && sized_container<X>
                    && max_sized_container<X>;

}  // namespace lenient

// The requirements as the standard states them, which are the default. Each concept is its lenient counterpart plus the
// requirements the lenient one relaxes, so it subsumes that counterpart.
inline namespace strict {

// The member types and iteration of [container.reqmts].
template<class X>
concept iterable_container = lenient::iterable_container<X> && detail::strict_iteration<X>;

// [container.reqmts].
template<class X>
concept container = lenient::container<X> && iterable_container<X>;

}  // namespace strict

namespace lenient {

template<class X>
concept contiguous_container = container<X> && std::contiguous_iterator<typename X::iterator> && std::contiguous_iterator<typename X::const_iterator>;

}  // namespace lenient

inline namespace strict {

// The contiguous container of [container.reqmts].
template<class X>
concept contiguous_container = lenient::contiguous_container<X> && container<X> && cpp17_random_access_iterator<typename X::iterator>
                               && cpp17_random_access_iterator<typename X::const_iterator>;

}  // namespace strict

namespace detail {

// The member types and members of [container.rev.reqmts], apart from the iterator category.
template<class X>
concept reverse_iteration_members =
    std::same_as<typename X::reverse_iterator, std::reverse_iterator<typename X::iterator>>
    && std::same_as<typename X::const_reverse_iterator, std::reverse_iterator<typename X::const_iterator>> && requires(X& a, X const& c) {
         { a.rbegin() } -> std::same_as<typename X::reverse_iterator>;
         { a.rend() } -> std::same_as<typename X::reverse_iterator>;
         { c.rbegin() } -> std::same_as<typename X::const_reverse_iterator>;
         { c.rend() } -> std::same_as<typename X::const_reverse_iterator>;
         { a.crbegin() } -> std::same_as<typename X::const_reverse_iterator>;
         { a.crend() } -> std::same_as<typename X::const_reverse_iterator>;
         { c.crbegin() } -> std::same_as<typename X::const_reverse_iterator>;
         { c.crend() } -> std::same_as<typename X::const_reverse_iterator>;
       };

// Single atomic constraints, for the reason given at strict_iteration.

template<class X>
concept cpp17_bidirectional_iteration = requires { requires cpp17_bidirectional_iterator<typename X::iterator>; };

template<class X>
concept relaxed_bidirectional_iteration = requires { requires std::bidirectional_iterator<typename X::iterator>; };

}  // namespace detail

namespace lenient {

template<class X>
concept reversible_container =
    container<X> && (detail::cpp17_bidirectional_iteration<X> || detail::relaxed_bidirectional_iteration<X>) && detail::reverse_iteration_members<X>;

}  // namespace lenient

inline namespace strict {

// [container.rev.reqmts], whose category requirement names the iterator type alone.
template<class X>
concept reversible_container = lenient::reversible_container<X> && container<X> && detail::cpp17_bidirectional_iteration<X>;

}  // namespace strict

namespace detail {

// The exposition-only boolean-testable of [concept.booleantestable].

template<class T>
concept boolean_testable_impl = std::convertible_to<T, bool>;

template<class T>
concept boolean_testable = boolean_testable_impl<T> && requires(T&& t) {
  { !std::forward<T>(t) } -> boolean_testable_impl;
};

// The exposition-only synth-three-way and synth-three-way-result of [expos.only.entity].

struct synth_three_way_fn {
  template<class T, class U>
  constexpr auto operator()(T const& t, U const& u) const
    requires requires {
      { t < u } -> boolean_testable;
      { u < t } -> boolean_testable;
    }
  {
    if constexpr (std::three_way_comparable_with<T, U>) {
      return t <=> u;
    } else {
      if (t < u) return std::weak_ordering::less;
      if (u < t) return std::weak_ordering::greater;
      return std::weak_ordering::equivalent;
    }
  }
};

inline constexpr synth_three_way_fn synth_three_way{};

template<class T, class U = T>
using synth_three_way_result = decltype(synth_three_way(std::declval<T&>(), std::declval<U&>()));

}  // namespace detail

// a <=> b of [container.opt.reqmts], which needs only value_type. C++20 lets a and b both be possibly const; C++23 makes
// a non-const.
template<class X>
concept three_way_comparable_container = requires(X& a, X const& c) {
  { a <=> a } -> std::same_as<detail::synth_three_way_result<typename X::value_type>>;
  { a <=> c } -> std::same_as<detail::synth_three_way_result<typename X::value_type>>;
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS <= 202002L
  { c <=> a } -> std::same_as<detail::synth_three_way_result<typename X::value_type>>;
  { c <=> c } -> std::same_as<detail::synth_three_way_result<typename X::value_type>>;
#endif
};

namespace detail {

// The members of [container.alloc.reqmts] that the container requirements do not already state, where t is a possibly
// const lvalue or a const rvalue, rv a non-const rvalue and m a non-const lvalue of the allocator type.
template<class X>
concept allocator_aware_members = std::same_as<typename X::allocator_type::value_type, typename X::value_type> && requires(X const& c) {
  { c.get_allocator() } -> std::same_as<typename X::allocator_type>;
  requires std::is_constructible_v<X, typename X::allocator_type&>;
  requires std::is_constructible_v<X, X&, typename X::allocator_type&>;
  requires std::is_constructible_v<X, X const&, typename X::allocator_type&>;
  requires std::is_constructible_v<X, X const, typename X::allocator_type&>;
  requires std::is_constructible_v<X, X, typename X::allocator_type&>;
};

}  // namespace detail

namespace lenient {

template<class X>
concept allocator_aware_container = container<X> && detail::allocator_aware_members<X>;

}  // namespace lenient

inline namespace strict {

// [container.alloc.reqmts].
template<class X>
concept allocator_aware_container = lenient::allocator_aware_container<X> && container<X>;

}  // namespace strict

namespace detail {

// A Cpp17 input iterator and no more. [sequence.reqmts] lets i and j be any Cpp17 input iterators whose elements are
// implicitly convertible to value_type; a prvalue of T converts to T whether or not T can be copied or moved.
template<class T>
struct cpp17_input_iterator_archetype {
  using iterator_category = std::input_iterator_tag;
  using value_type = T;
  using difference_type = std::ptrdiff_t;
  using pointer = void;
  using reference = T;

  reference operator*() const;
  cpp17_input_iterator_archetype& operator++();
  cpp17_input_iterator_archetype operator++(int);
  bool operator==(cpp17_input_iterator_archetype const&) const;
};

// An input range and no more, with a move-only iterator and a sentinel of another type. [sequence.reqmts] lets rg be any
// container-compatible-range<T>, whose elements are prvalues of T for the same reason as above.
template<class T>
struct input_range_archetype {
  struct iterator {
    using iterator_concept = std::input_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;

    iterator(iterator&&);
    iterator& operator=(iterator&&);

    T operator*() const;
    iterator& operator++();
    void operator++(int);
  };

  struct sentinel {
    bool operator==(iterator const&) const;
  };

  iterator begin();
  sentinel end();
};

}  // namespace detail

// The constructors of [sequence.reqmts], which do not depend on how iterators and references are checked. Args are
// arguments that follow the ones the requirements name, such as an allocator: fill_constructible_container<X, Args...>
// checks X(n, t, args...).

// X u(n, t);, where t is an lvalue or a const rvalue.
template<class X, class... Args>
concept fill_constructible_container = requires(typename X::size_type n, typename X::value_type& t, typename X::value_type const& ct, Args&&... args) {
  X(n, t, std::forward<Args>(args)...);
  X(n, ct, std::forward<Args>(args)...);
  X(n, std::move(ct), std::forward<Args>(args)...);
};

// X u(i, j);, for any Cpp17 input iterators i and j.
template<class X, class... Args>
concept iterator_constructible_container = requires(
    detail::cpp17_input_iterator_archetype<typename X::value_type> i, detail::cpp17_input_iterator_archetype<typename X::value_type> j, Args&&... args
) { X(i, j, std::forward<Args>(args)...); };

// X(il).
template<class X, class... Args>
concept initializer_list_constructible_container =
    requires(std::initializer_list<typename X::value_type> il, Args&&... args) { X(il, std::forward<Args>(args)...); };

#ifdef __cpp_lib_containers_ranges
// X(from_range, rg), for any container-compatible-range rg.
template<class X, class... Args>
concept range_constructible_container =
    requires(detail::input_range_archetype<typename X::value_type>& rg, Args&&... args) { X(std::from_range, rg, std::forward<Args>(args)...); };
#endif

namespace detail {

// The operations of [sequence.reqmts] other than construction, where t is an lvalue or a const rvalue, rv a non-const
// rvalue, and args each of those.
template<class X>
concept sequence_modifiers =
    requires(X& a, typename X::const_iterator p, typename X::const_iterator q, typename X::const_iterator q1, typename X::const_iterator q2,
             typename X::size_type n, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv,
             std::initializer_list<typename X::value_type> il, cpp17_input_iterator_archetype<typename X::value_type> i,
             cpp17_input_iterator_archetype<typename X::value_type> j) {
      { a = il } -> std::same_as<X&>;
      { a.emplace(p, t) } -> std::same_as<typename X::iterator>;
      { a.emplace(p, ct) } -> std::same_as<typename X::iterator>;
      { a.emplace(p, std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.emplace(p, std::move(rv)) } -> std::same_as<typename X::iterator>;
      { a.insert(p, t) } -> std::same_as<typename X::iterator>;
      { a.insert(p, ct) } -> std::same_as<typename X::iterator>;
      { a.insert(p, std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.insert(p, std::move(rv)) } -> std::same_as<typename X::iterator>;
      { a.insert(p, n, t) } -> std::same_as<typename X::iterator>;
      { a.insert(p, n, ct) } -> std::same_as<typename X::iterator>;
      { a.insert(p, n, std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.insert(p, i, j) } -> std::same_as<typename X::iterator>;
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
      a.insert(p, il);
#else
      { a.insert(p, il) } -> std::same_as<typename X::iterator>;
#endif
      { a.erase(q) } -> std::same_as<typename X::iterator>;
      { a.erase(q1, q2) } -> std::same_as<typename X::iterator>;
      { a.clear() } -> std::same_as<void>;
      { a.assign(i, j) } -> std::same_as<void>;
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
      a.assign(il);
#else
      { a.assign(il) } -> std::same_as<void>;
#endif
      { a.assign(n, t) } -> std::same_as<void>;
      { a.assign(n, ct) } -> std::same_as<void>;
      { a.assign(n, std::move(ct)) } -> std::same_as<void>;
    }
#ifdef __cpp_lib_containers_ranges
    && requires(X& a, typename X::const_iterator p, input_range_archetype<typename X::value_type>& rg) {
         { a.insert_range(p, rg) } -> std::same_as<typename X::iterator>;
         { a.assign_range(rg) } -> std::same_as<void>;
       }
#endif
    ;

}  // namespace detail

namespace lenient {

template<class X>
concept sequence_container =
    container<X> && fill_constructible_container<X> && iterator_constructible_container<X> && initializer_list_constructible_container<X>
#ifdef __cpp_lib_containers_ranges
    && range_constructible_container<X>
#endif
    && detail::sequence_modifiers<X>;

}  // namespace lenient

inline namespace strict {

// [sequence.reqmts].
template<class X>
concept sequence_container = lenient::sequence_container<X> && container<X>;

}  // namespace strict

// The optional operations of [sequence.reqmts], which some sequence containers provide and others do not. Each needs only
// the member types it names.

// a.front().
template<class X>
concept front_accessible_container = requires(X& a, X const& c) {
  { a.front() } -> std::same_as<typename X::reference>;
  { c.front() } -> std::same_as<typename X::const_reference>;
};

// a.back().
template<class X>
concept back_accessible_container = requires(X& a, X const& c) {
  { a.back() } -> std::same_as<typename X::reference>;
  { c.back() } -> std::same_as<typename X::const_reference>;
};

// a.emplace_front(args), where args is an lvalue, a const rvalue or a non-const rvalue.
template<class X>
concept front_emplaceable_container = requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv) {
  { a.emplace_front(t) } -> std::same_as<typename X::reference>;
  { a.emplace_front(ct) } -> std::same_as<typename X::reference>;
  { a.emplace_front(std::move(ct)) } -> std::same_as<typename X::reference>;
  { a.emplace_front(std::move(rv)) } -> std::same_as<typename X::reference>;
};

// a.emplace_back(args), where args is an lvalue, a const rvalue or a non-const rvalue.
template<class X>
concept back_emplaceable_container = requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv) {
  { a.emplace_back(t) } -> std::same_as<typename X::reference>;
  { a.emplace_back(ct) } -> std::same_as<typename X::reference>;
  { a.emplace_back(std::move(ct)) } -> std::same_as<typename X::reference>;
  { a.emplace_back(std::move(rv)) } -> std::same_as<typename X::reference>;
};

// a.push_front(t) and a.push_front(rv).
template<class X>
concept front_pushable_container = requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv) {
  { a.push_front(t) } -> std::same_as<void>;
  { a.push_front(ct) } -> std::same_as<void>;
  { a.push_front(std::move(ct)) } -> std::same_as<void>;
  { a.push_front(std::move(rv)) } -> std::same_as<void>;
};

namespace detail {

template<class R, class X>
concept void_or_reference = std::same_as<R, void> || std::same_as<R, typename X::reference>;

// C++26 states the result of a.push_back(t) as void, yet lists inplace_vector as providing it, whose push_back returns
// reference ([inplace.vector.overview]). P0843R14, which added inplace_vector, had LEWG approve reference, so either is
// accepted from C++26.
template<class R, class X>
concept stated_push_back_result =
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202302L
    void_or_reference<R, X>;
#else
    std::same_as<R, void>;
#endif

template<class X>
concept stated_push_back_results = requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv) {
  { a.push_back(t) } -> stated_push_back_result<X>;
  { a.push_back(ct) } -> stated_push_back_result<X>;
  { a.push_back(std::move(ct)) } -> stated_push_back_result<X>;
  { a.push_back(std::move(rv)) } -> stated_push_back_result<X>;
};

}  // namespace detail

namespace lenient {

// a.push_back(t) and a.push_back(rv), which may also yield reference in every standard, as P0843R14 approved for
// inplace_vector.
template<class X>
concept back_pushable_container = requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv) {
  { a.push_back(t) } -> detail::void_or_reference<X>;
  { a.push_back(ct) } -> detail::void_or_reference<X>;
  { a.push_back(std::move(ct)) } -> detail::void_or_reference<X>;
  { a.push_back(std::move(rv)) } -> detail::void_or_reference<X>;
};

}  // namespace lenient

inline namespace strict {

// a.push_back(t) and a.push_back(rv).
template<class X>
concept back_pushable_container = lenient::back_pushable_container<X> && detail::stated_push_back_results<X>;

}  // namespace strict

// a.prepend_range(rg), for any container-compatible-range rg.
template<class X>
concept range_prependable_container = requires(X& a, detail::input_range_archetype<typename X::value_type>& rg) {
  { a.prepend_range(rg) } -> std::same_as<void>;
};

// a.append_range(rg), for any container-compatible-range rg.
template<class X>
concept range_appendable_container = requires(X& a, detail::input_range_archetype<typename X::value_type>& rg) {
  { a.append_range(rg) } -> std::same_as<void>;
};

// a.pop_front().
template<class X>
concept front_poppable_container = requires(X& a) {
  { a.pop_front() } -> std::same_as<void>;
};

// a.pop_back().
template<class X>
concept back_poppable_container = requires(X& a) {
  { a.pop_back() } -> std::same_as<void>;
};

// a[n].
template<class X>
concept indexable_container = requires(X& a, X const& c, typename X::size_type n) {
  { a[n] } -> std::same_as<typename X::reference>;
  { c[n] } -> std::same_as<typename X::const_reference>;
};

// a.at(n).
template<class X>
concept checked_indexable_container = requires(X& a, X const& c, typename X::size_type n) {
  { a.at(n) } -> std::same_as<typename X::reference>;
  { c.at(n) } -> std::same_as<typename X::const_reference>;
};

namespace detail {

// map and multimap have mapped_type; set and multiset do not.
template<class X>
concept has_mapped_type = requires { typename X::mapped_type; };

// The member types of [associative.reqmts]: value_type is pair<const Key, T> for map and multimap and Key for set and
// multiset; node_type is a node-handle whose public nested types are those of X; both comparison types are binary
// predicates; and the iterators of a set are constant iterators.
template<class X>
concept associative_member_types =
    requires(typename X::key_compare& comp, typename X::value_compare& value_comp, typename X::key_type const& k, typename X::value_type const& v) {
      static_cast<bool>(comp(k, k));
      static_cast<bool>(value_comp(v, v));
    }
    && ((has_mapped_type<X> && std::same_as<typename X::value_type, std::pair<typename X::key_type const, typename X::mapped_type>>)
        || (!has_mapped_type<X> && std::same_as<typename X::value_type, typename X::key_type>))
    && std::same_as<typename X::node_type::allocator_type, typename X::allocator_type>
    && ((has_mapped_type<X> && std::same_as<typename X::node_type::key_type, typename X::key_type>
         && std::same_as<typename X::node_type::mapped_type, typename X::mapped_type>)
        || (!has_mapped_type<X> && std::same_as<typename X::node_type::value_type, typename X::value_type>))
    && (has_mapped_type<X>
        || (!std::indirectly_writable<typename X::iterator, typename X::value_type const&>
            && !std::indirectly_writable<typename X::iterator, typename X::value_type&&>));

// [forward.iterators]: the reference type of a constant iterator, such as the iterator of a set, is const T&.
template<class X>
concept cpp17_constant_set_iterator = has_mapped_type<X> || std::same_as<std::iter_reference_t<typename X::iterator>, typename X::value_type const&>;

// The constructors of [associative.reqmts], where c is a possibly const key_compare.
template<class X>
concept associative_constructors =
    std::is_constructible_v<X, typename X::key_compare&> && std::is_constructible_v<X, typename X::key_compare const&> && iterator_constructible_container<X>
    && iterator_constructible_container<X, typename X::key_compare&> && iterator_constructible_container<X, typename X::key_compare const&>
    && initializer_list_constructible_container<X> && initializer_list_constructible_container<X, typename X::key_compare&>
    && initializer_list_constructible_container<X, typename X::key_compare const&>
#ifdef __cpp_lib_containers_ranges
    && range_constructible_container<X> && range_constructible_container<X, typename X::key_compare&>
    && range_constructible_container<X, typename X::key_compare const&>
#endif
    ;

// The operations of [associative.reqmts] other than construction whose results do not depend on whether X supports unique
// keys, where b is possibly const, t an lvalue or a const rvalue, rv a non-const rvalue, args each of those, and a2 of
// type X.
template<class X>
concept associative_operations =
    requires(X& a, X const& b, X& a2, typename X::const_iterator p, typename X::const_iterator q, typename X::const_iterator q1,
             typename X::const_iterator q2, typename X::iterator r, typename X::value_type& t, typename X::value_type const& ct,
             typename X::value_type&& rv, typename X::key_type& k, typename X::node_type&& nh, std::initializer_list<typename X::value_type> il,
             cpp17_input_iterator_archetype<typename X::value_type> i, cpp17_input_iterator_archetype<typename X::value_type> j) {
      { a = il } -> std::same_as<X&>;
      { a.key_comp() } -> std::same_as<typename X::key_compare>;
      { b.key_comp() } -> std::same_as<typename X::key_compare>;
      { a.value_comp() } -> std::same_as<typename X::value_compare>;
      { b.value_comp() } -> std::same_as<typename X::value_compare>;
      { a.emplace_hint(p, t) } -> std::same_as<typename X::iterator>;
      { a.emplace_hint(p, ct) } -> std::same_as<typename X::iterator>;
      { a.emplace_hint(p, std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.emplace_hint(p, std::move(rv)) } -> std::same_as<typename X::iterator>;
      { a.insert(p, t) } -> std::same_as<typename X::iterator>;
      { a.insert(p, ct) } -> std::same_as<typename X::iterator>;
      { a.insert(p, std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.insert(p, std::move(rv)) } -> std::same_as<typename X::iterator>;
      { a.insert(i, j) } -> std::same_as<void>;
#if YK_CONTAINER_CONCEPTS_CPLUSPLUS > 202002L
      a.insert(il);
#else
      { a.insert(il) } -> std::same_as<void>;
#endif
      { a.insert(p, std::move(nh)) } -> std::same_as<typename X::iterator>;
      { a.extract(k) } -> std::same_as<typename X::node_type>;
      { a.extract(q) } -> std::same_as<typename X::node_type>;
      { a.merge(a2) } -> std::same_as<void>;
      { a.erase(k) } -> std::same_as<typename X::size_type>;
      { a.erase(q) } -> std::same_as<typename X::iterator>;
      { a.erase(r) } -> std::same_as<typename X::iterator>;
      { a.erase(q1, q2) } -> std::same_as<typename X::iterator>;
      { a.clear() } -> std::same_as<void>;
      { a.find(k) } -> std::same_as<typename X::iterator>;
      { b.find(k) } -> std::same_as<typename X::const_iterator>;
      { a.count(k) } -> std::same_as<typename X::size_type>;
      { b.count(k) } -> std::same_as<typename X::size_type>;
      { a.contains(k) } -> std::same_as<bool>;
      { b.contains(k) } -> std::same_as<bool>;
      { a.lower_bound(k) } -> std::same_as<typename X::iterator>;
      { b.lower_bound(k) } -> std::same_as<typename X::const_iterator>;
      { a.upper_bound(k) } -> std::same_as<typename X::iterator>;
      { b.upper_bound(k) } -> std::same_as<typename X::const_iterator>;
      { a.equal_range(k) } -> std::same_as<std::pair<typename X::iterator, typename X::iterator>>;
      { b.equal_range(k) } -> std::same_as<std::pair<typename X::const_iterator, typename X::const_iterator>>;
    }
#ifdef __cpp_lib_containers_ranges
    && requires(X& a, input_range_archetype<typename X::value_type>& rg) {
         { a.insert_range(rg) } -> std::same_as<void>;
       }
#endif
    ;

// The a_uniq rows of [associative.reqmts].
template<class X>
concept unique_key_operations =
    requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv, typename X::node_type&& nh) {
      { a.emplace(t) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.emplace(ct) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.emplace(std::move(ct)) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.emplace(std::move(rv)) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.insert(t) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.insert(ct) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.insert(std::move(ct)) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.insert(std::move(rv)) } -> std::same_as<std::pair<typename X::iterator, bool>>;
      { a.insert(std::move(nh)) } -> std::same_as<typename X::insert_return_type>;
    };

// The a_eq rows of [associative.reqmts].
template<class X>
concept equivalent_key_operations =
    requires(X& a, typename X::value_type& t, typename X::value_type const& ct, typename X::value_type&& rv, typename X::node_type&& nh) {
      { a.emplace(t) } -> std::same_as<typename X::iterator>;
      { a.emplace(ct) } -> std::same_as<typename X::iterator>;
      { a.emplace(std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.emplace(std::move(rv)) } -> std::same_as<typename X::iterator>;
      { a.insert(t) } -> std::same_as<typename X::iterator>;
      { a.insert(ct) } -> std::same_as<typename X::iterator>;
      { a.insert(std::move(ct)) } -> std::same_as<typename X::iterator>;
      { a.insert(std::move(rv)) } -> std::same_as<typename X::iterator>;
      { a.insert(std::move(nh)) } -> std::same_as<typename X::iterator>;
    };

}  // namespace detail

namespace lenient {

template<class X>
concept associative_container = allocator_aware_container<X> && (detail::cpp17_bidirectional_iteration<X> || detail::relaxed_bidirectional_iteration<X>)
                                && detail::associative_member_types<X> && detail::associative_constructors<X> && detail::associative_operations<X>
                                && (detail::unique_key_operations<X> || detail::equivalent_key_operations<X>);

template<class X>
concept unique_key_associative_container = associative_container<X> && detail::unique_key_operations<X>;

template<class X>
concept equivalent_key_associative_container = associative_container<X> && detail::equivalent_key_operations<X>;

}  // namespace lenient

inline namespace strict {

// [associative.reqmts], with keys of key_type.
template<class X>
concept associative_container =
    lenient::associative_container<X> && allocator_aware_container<X> && detail::cpp17_bidirectional_iteration<X> && detail::cpp17_constant_set_iterator<X>;

// An associative container that supports unique keys, such as set and map.
template<class X>
concept unique_key_associative_container = lenient::unique_key_associative_container<X> && associative_container<X>;

// An associative container that supports equivalent keys, such as multiset and multimap.
template<class X>
concept equivalent_key_associative_container = lenient::equivalent_key_associative_container<X> && associative_container<X>;

}  // namespace strict

}  // namespace yk::container_concepts

#endif  // YK_CONTAINER_CONCEPTS_HPP
