#ifndef UTILS_GEOMETRY_HPP
#define UTILS_GEOMETRY_HPP
#include <cstdint>

namespace utils {
class Point {
public:
  constexpr Point(int_fast32_t x, int_fast32_t y) : _x{x}, _y{y} {}
  constexpr int_fast32_t x() const { return _x; }
  constexpr int_fast32_t y() const { return _y; }
  bool operator==(const Point &) const = default;

private:
  int_fast32_t _x;
  int_fast32_t _y;
};

class Displacement {
public:
  constexpr Displacement(int_fast32_t dx, int_fast32_t dy) : _dx{dx}, _dy{dy} {}
  constexpr int_fast32_t dx() const { return _dx; }
  constexpr int_fast32_t dy() const { return _dy; }
  bool operator==(const Displacement &) const = default;

private:
  int_fast32_t _dx;
  int_fast32_t _dy;
};

inline Displacement operator-(Point a, Point b) {
  return Displacement{a.x() - b.x(), a.y() - b.y()};
}

inline Displacement operator-(Displacement d) {
  return Displacement{-d.dx(), -d.dy()};
}

inline Point operator+(Point p, Displacement d) {
  return Point{p.x() + d.dx(), p.y() + d.dy()};
}
}; // namespace utils
#endif
