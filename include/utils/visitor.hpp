#ifndef UTILS_VISITOR_HPP
#define UTILS_VISITOR_HPP
namespace utils {
template <typename... Operators> struct Visitor : Operators... {
  using Operators::operator()...;
};
} // namespace utils
#endif
