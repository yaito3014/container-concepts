#ifndef YK_CONTAINER_CONCEPTS_HPP
#define YK_CONTAINER_CONCEPTS_HPP

#include <concepts>
#include <iterator>
#include <type_traits>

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

}  // namespace yk::container_concepts

#endif  // YK_CONTAINER_CONCEPTS_HPP
