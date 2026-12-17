#pragma once
#include <QtGui>
#include <algorithm>
#include <array>
#include <cmath>
using namespace std;
using P = QPointF;
using R = QRectF;
using C = QColor;
const double Pi = M_PI, tau = 2 * Pi;
double sq(double x) { return x * x; }
double unit(double x) { return clamp(x, 0., 1.); }
double mix(double x, double y, double v) { return x + (y - x) * v; }
double sm(double x) {
  x = unit(x);
  return x * x * (3 - 2 * x);
}
double smooth(double a, double b, double v) { return sm((v - a) / (b - a)); }
struct Color {
  double r, g, b;
  Color operator*(double k) const { return {r * k, g * k, b * k}; }
  Color operator+(Color k) const { return {r + k.r, g + k.g, b + k.b}; }
  QRgb to(double a = 1) const {
    return qRgba(clamp(int(r + .5), 0, 255), clamp(int(g + .5), 0, 255), clamp(int(b + .5), 0, 255),
                 clamp(int(a * 255 + .5), 0, 255));
  }
};
Color mix(Color a, Color b, double t) { return a * (1 - t) + b * t; }
double hash2(int x, int y) {
  unsigned h = unsigned(x) * 0x66daf92bu + unsigned(y) * 0xbe485af7u;
  h = (h ^ (h >> 16)) * 0x7feb352dU;
  h = (h ^ (h >> 15)) * 0x846ca68bU;
  h ^= h >> 16;
  return (double(h) / 2147483648. - 1.);
}
double noise(double x, double y) {
  int u = floor(x), v = floor(y);
  double a = sm(x - u), b = sm(y - v);
  return mix(mix(hash2(u, v), hash2(u + 1, v), a), mix(hash2(u, v + 1), hash2(u + 1, v + 1), a), b);
}
double fbm(double x, double y, int n = 5) {
  double a = 1, h = 0;
  for (int i = 0; i < n; ++i) {
    h += a * noise(x, y);
    double z = 1.7 * x - 1.1 * y;
    y = x * 1.1 + y * 1.7 + 9.4;
    x = z + 7.13;
    a *= .5;
  }
  return h;
}
