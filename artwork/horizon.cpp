// The film's orbit.h supplies the noise, colour math and coordinate conventions.
// Camera coordinates are relative to the centre of a 3840 x 1080 gate.
#include "orbit.h"
#include <cstdio>

namespace {
constexpr int height = 1080;
constexpr int skyW = 4096, skyH = 1248;
constexpr double loopSeconds = 16, settle = 4.1;

double random01(int seed, int i) { return .5 + .5 * hash2(seed, i); }

struct Camera {
  bool loop;
  double phase, pull, turns, roll, radius;
  P centre, drift;
  double moonSpread = 0;

  Camera(bool repeat, double seconds) : loop(repeat) {
    // All loop channels are periodic. The intro has zero velocity and
    // acceleration at its destination, with a short hold for the hand-off.
    double t = unit(seconds / settle);
    pull = loop ? 0 : (1 - t) * (1 - t) * (1 - t) * (1 + 1.55 * t);
    phase = loop ? tau * seconds / loopSeconds : -5.2 * pull;
    turns = phase / tau;
    if (loop) {
      centre = P(108 + 27 * sin(phase), -31 - 17 * cos(phase));
      radius = 316 + 9 * cos(phase);
      roll = .326 + .023 * sin(phase);
      drift = P(118 * sin(phase), 56 * cos(phase));
    } else {
      centre = P(720 * pull, 452 * pull);
      radius = 386 * (1 + 1.93 * pull);
      roll = .358 - .164 * pull;
      drift = P(-420 * pull, -195 * pull);
    }
  }
  double tilt() const { return .185 + .044 * pull + .007 * sin(phase); }

  // The clock needs open sky above the limb while the lock is idle.
  // Begin at rest, accelerate briefly, then coast into Horizon's exact pose.
  static Camera unlock(double seconds) {
    Camera c(false, settle);
    double t = unit(seconds / 1.94);
    c.pull = pow(1 - t, 4) * (1 + 4 * t);
    c.centre = P(275 * c.pull, 1073 * c.pull);
    c.radius = 386 + 864 * c.pull;
    c.roll -= .127 * c.pull;
    c.phase = -2.72 * c.pull;
    c.turns = c.phase / tau;
    c.drift = P(-278 * c.pull, -208 * c.pull);
    // Keep the side moons outside the 21:9 lock crop, inside the 32:9 sky.
    c.moonSpread = 285 * c.pull;
    return c;
  }
  P nearMoon() const { return P(-658 + .67 * drift.x(), .88 * drift.y()); }
  double moonRadius() const { return 76 + 6 * cos(phase); }

  // Half-width of the rotated outer ellipse, projected onto the screen.
  double margin16x10() const {
    double ring = 2.21 * radius * sqrt(sq(cos(roll)) + sq(tilt() * sin(roll)));
    double margin = height * .8 - abs(centre.x()) - ring;
    return loop ? std::min(margin, height * .8 - abs(nearMoon().x()) - moonRadius()) : margin;
  }
};

// Extend the film's dust lane into both wings. Work in a single coordinate
// system so the light and noise stay continuous through the 16:9 gate.
QImage skyMap() {
  QImage bg(skyW * 2, skyH * 2, QImage::Format_RGB32);
  auto data = bg.bits();
#pragma omp parallel for schedule(dynamic)
  for (int i = 0; i < skyH * 2; ++i) {
    auto line = (QRgb *)(data + i * bg.bytesPerLine());
    for (int j = 0; j < skyW * 2; ++j) {
      double x = (j + .5 - skyW) / 2160, y = (i + .5 - skyH) / 2160;
      double n = fbm(3.13 * x + 3.46, 4.41 * y + 1.9, 8);
      double curl = fbm(6 * x + 1.57 * n, 8 * y + .5 * n, 7);
      double d = y + .227 * x - .088 * sin(4.5 * x + .5) + .084 * n;
      double lane = exp(-5.4 * abs(d));
      double dust = unit((1 + .46 * n + .42 * curl) * lane * .69);
      double threads = fbm(15 * x + 1.25 * curl, 20 * y + .9 * n, 6);
      double smoke = unit(dust * (.78 + .22 * threads + .19 * curl));
      // A cool zenith above a warm, backlit dust lane. Keep details
      // visible even in the outer wings of the double-wide picture.
      Color c = mix({108, 183, 213}, {255, 242, 211}, smooth(-.65, .49, y + .09 * n + .055 * x));
      c = mix(c, {241, 252, 248}, unit(.58 * dust + .64 * smoke));
      c = mix(c, {255, 182, 127}, unit(smoke * (.22 + .77 * smooth(-.2, .9, x))));
      c = mix(c, {82, 171, 183}, unit(.25 * dust * smooth(.0, -1.3, x)));
      c = mix(c, {255, 206, 155}, .58 * smooth(.19, .62, y + .05 * n));
      line[j] = (c + Color{1, 1, 1} * (1.9 * hash2(j, i))).to();
    }
  }
  return bg;
}

void glow(QPainter &p, P pos, double size, C tint) {
  QRadialGradient g(pos, size);
  g.setColorAt(0, tint);
  tint.setAlpha(tint.alpha() / 4);
  g.setColorAt(.32, tint);
  tint.setAlpha(0);
  g.setColorAt(1, tint);
  p.setBrush(g);
  p.drawEllipse(pos, size, size);
}

void stars(QPainter &p, const Camera &c) {
  for (int i = 0; i < 2480; i++) {
    double z = random01(7, i), power = pow(z, 7);
    P pos(hash2(3, i) * 2280, hash2(4, i) * 727);
    pos = pos * (1 + .21 * z * c.pull) + c.drift * (.12 + .6 * z * z);
    double a = (.28 + .22 * hash2(8, i) + .49 * power) * (.81 + .19 * sin((2 + i % 4) * c.phase + i));
    double r = .46 + .25 * z + 1.23 * power;
    C tint = i % 6 == 0 ? C(255, 247, 185) : C(255, 255, 255);
    if (z > .974) {
      tint.setAlphaF(.24 * a);
      glow(p, pos, 8 * r, tint);
      tint.setAlphaF(.47 * a);
      p.setBrush(tint);
      p.drawEllipse(pos, r * 3.1, .54);
      p.drawEllipse(pos, .56, r * 3.7);
    }
    tint.setAlphaF(a);
    p.setBrush(tint);
    p.drawEllipse(pos, r, r);
  }
}

// A fleeting streak like the one crossing the desktop in the film.
void streak(QPainter &p, double u, double x, double y, double span) {
  if (u <= 0 || u >= 1)
    return;
  p.save();
  p.setOpacity(smooth(0, .18, u) * smooth(1, .60, u));
  p.translate(x + span * u, y - span * .27 * u);
  p.rotate(-15);
  QLinearGradient g(-245, 0, 0, 0);
  g.setColorAt(0, C(245, 241, 201, 0));
  g.setColorAt(.85, C(255, 225, 175, 157));
  g.setColorAt(1, C(254, 245, 200, 234));
  p.setBrush(g);
  QPolygonF tail{P(-245, 0), P(0, -1.5), P(0, 1.5)};
  p.drawPolygon(tail);
  glow(p, P(), 15, C(129, 215, 255, 170));
  p.setBrush(C("#fff4d8"));
  p.drawEllipse(P(), 2.75, 2.4);
  p.restore();
}

// Faint elliptical tracks from the film, with a pair of small beacons.
void tracks(QPainter &p, const Camera &c) {
  p.save();
  p.translate(c.drift * .27);
  p.rotate(-14);
  for (int i = 0; i < 2; ++i) {
    double a = 1570 + 140 * i, b = 364 + 54 * i, angle = 2.61 + i * 3.1 + .14 * sin(c.phase + i);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(C(32, 97, 128, i ? 36 : 58), 1.0));
    p.drawEllipse(P(), a, b);
    p.setPen(Qt::NoPen);
    P pos(a * cos(angle), b * sin(angle));
    glow(p, pos, 15, C(255, 189, 110, 76));
    p.setBrush(C(189, 79, 35, 217));
    p.drawEllipse(pos, 3., 3.);
  }
  p.restore();
}

QImage satellite(bool amber) {
  constexpr int size = 768;
  QImage im(size, size, QImage::Format_ARGB32);
  im.fill(0);
  for (int i = 0; i < size; i++) {
    QRgb *line = (QRgb *)im.scanLine(i);
    for (int j = 0; j < size; j++) {
      double x = (j + .5) / 384 - 1, y = (i + .5) / 384 - 1, d = 1 - x * x - y * y;
      if (d < 0)
        continue;
      double z = sqrt(d);
      double n = fbm(6 * x + z * 2, 5 * y - 2 * z, 8);
      double rock = .74 + .25 * n + .16 * fbm(23 * x + 6 * n, 26 * y + 2 * z, 6);
      double lum = -.84 * x - .47 * y + (amber ? .36 : -.20) * z + .08 * n;
      Color light = amber ? Color{255, 170, 87} : Color{163, 232, 247};
      Color c = mix({28, 73, 108}, {62, 129, 153}, unit(.57 + .17 * n - .33 * x));
      c = mix(c, light * (rock * (.64 + .74 * lum)), smooth(-.08, .22, lum));
      c = c + light * (exp(-24 * d) * (.12 + .61 * unit(lum + .3)));
      line[j] = c.to(smooth(0, .006, d));
    }
  }
  return im.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

void moon(QPainter &p, const QImage &im, P pos, double r) {
  glow(p, pos, 1.8 * r, C(86, 166, 200, 43));
  p.drawImage(R(pos.x() - r, pos.y() - r, 2 * r, 2 * r), im);
}

// One repeating longitude tile. Advecting it around a sphere keeps the
// terminator, limb and projected latitude independent of the cloud motion.
class Clouds {
  static constexpr int w = 1536, h = 4096;
  vector<float> map = vector<float>((w + 1) * h);

  static double density(double lon, double lat) {
    double s = lat + fbm(lon * 2.7, lat * 8) * .014 + fbm(8 * lon, lat * 24, 3) * .008;
    return sin(26 * s + .4) + .43 * sin(70 * s) + .29 * sin(168 * s + .65) +
           .2 * fbm(3 * lon, s * 130) + .06 * fbm(9 * lon, 420 * s);
  }

public:
  Clouds() {
#pragma omp parallel for
    for (int y = 0; y < h; y++) {
      double lat = (y / double(h - 1) - .5) * 2.1;
      for (int x = 0; x <= w; x++) {
        double u = x / double(w);
        map[y * (w + 1) + x] = mix(density(u, lat), density(u - 1, lat), sm(u));
      }
    }
  }
  double sample(double lon, double lat) const {
    double u = w * (lon - floor(lon)), v = (lat / 2.1 + .5) * (h - 1);
    int x = int(u), y = int(v);
    auto a = map.data() + y * (w + 1) + x;
    return mix(mix(a[0], a[1], u - x), mix(a[w + 1], a[w + 2], u - x), v - y);
  }
};

// Integrated ring opacity. The footprint of a pixel is much wider on the
// foreshortened side. Averaging over that interval prevents crawling lines.
class Rings {
  static constexpr int n = 16384;
  array<double, n + 1> sum{};

public:
  Rings() {
    for (int i = 0; i < n; ++i) {
      double d = 1.2 + (i + .5) * 1.1 / n;
      double b =
          .57 + .22 * sin(169 * d) + .10 * sin(743 * d) + .11 * sin(28 * d) + .18 * noise(440 * d, 0);
      double bands = smooth(1.23, 1.43, d) * smooth(1.82, 1.78, d) +
                     .64 * smooth(1.846, 1.86, d) * smooth(2.04, 2.035, d) +
                     .7 * smooth(2.1, 2.11, d) * smooth(2.14, 2.12, d) +
                     .55 * smooth(2.19, 2.2, d) * smooth(2.21, 2.20, d);
      sum[i + 1] = sum[i] + unit(b * bands);
    }
  }
  double integral(double i) const {
    if (i <= 0)
      return 0;
    if (i >= n)
      return sum[n];
    int a = int(i);
    return mix(sum[a], sum[a + 1], i - a);
  }
  double opacity(double d, double span) const {
    double i = (d - 1.2) * n / 1.1, r = .5 * span * n / 1.1;
    return (integral(i + r) - integral(i - r)) / (2 * r);
  }
};

Color rgb(QRgb value) { return {double(qRed(value)), double(qGreen(value)), double(qBlue(value))}; }

void planet(QImage &frame, const Camera &c, const Clouds &clouds, const Rings &rings) {
  double scale = double(frame.height()) / height;
  double r = c.radius * scale, tilt = c.tilt();
  double cx = frame.width() * .5 + scale * c.centre.x(),
         cy = frame.height() * .5 + scale * c.centre.y();
  double cs = cos(c.roll), sn = sin(c.roll);
  int left = max(0, int(cx - 2.25 * r)), right = min(frame.width(), int(cx + 2.25 * r));
  auto data = frame.bits();
  int stride = frame.bytesPerLine();
#pragma omp parallel for schedule(dynamic, 8)
  for (int i = 0; i < frame.height(); i++) {
    QRgb *line = (QRgb *)(data + i * stride);
    for (int j = left; j < right; j++) {
      double x = (j + .5 - cx) / r, y = (i + .5 - cy) / r, X = x * cs - y * sn, Y = x * sn + y * cs;
      double L = sqrt(x * x + y * y), e = 1 - L;
      double d = sqrt(sq(X) + sq(Y / tilt));
      if (L > 1.82 && (d > 2.23 || d < 1.21))
        continue;
      double light = unit((-.72 * x - .69 * y + .22) * .86);
      double grain = hash2(j, i);
      Color base = rgb(line[j]), col = base;
      if (e > -.82) {
        double a =
            (.32 * exp(min(e, 0.) * 17) + .47 * exp(min(e, 0.) * 100) + .08 * exp(min(e, 0.) * 4)) *
            (.04 + light);
        col = mix(base, {255, 247, 205}, a);
      }
      if (e * r > -.5) {
        double z = sqrt(max(0., 1. - L * L));
        double lat = Y * sqrt(1 - tilt * tilt) + z * tilt;
        double lon = atan2(X, z) - c.turns;
        double density = clouds.sample(lon, lat);
        double lum = -.775 * x - .632 * y + .42 * z;
        double day = smooth(-.28, .42, lum);
        Color shade = mix({14, 58, 95}, {61, 138, 155}, unit(.45 + density * .26));
        Color sun = mix({205, 67, 33}, {255, 176, 89}, unit(.51 + .36 * density));
        sun = mix(sun, {255, 238, 186}, smooth(.25, 1.55, density));
        Color body = mix(shade, sun * (.83 + .22 * lum), day);
        // The narrow penumbra cast by the rings falls just below the equator.
        double shadow = smooth(-.04, .04, lat) * smooth(.29, .10, lat) * smooth(-.36, .1, -X);
        body = body * (1 - .28 * shadow);
        body = body + Color{48, 69, 78} * (light * exp(-e * 13)) +
               Color{235, 220, 159} * (exp(-e * 155) * (.08 + .76 * light)) +
               Color{75, 120, 132} * ((1 - light) * exp(-e * 57) * unit(y + .4));
        body = body + Color{3, 5, 7} * ((1 + .45 * grain) * (.65 + .9 * day));
        col = mix(col, body, unit(e * r + .5));
      }
      if (d > 1.21 && d < 2.23 && (L > 1 || Y > 0)) {
        double span = sqrt(sq(X) + sq(Y / (tilt * tilt))) / (r * d);
        double a = rings.opacity(d, span);
        double sun = 1 - .92 * smooth(-.42, .25, X) *
                             smooth(1.3, 1.08, sqrt(sq(Y / tilt - X * .52) + sq(Y * 2.1)));
        Color band = mix({191, 73, 30}, {250, 145, 52}, .5 + .45 * sin(36 * d));
        band = mix(band, {27, 96, 123}, smooth(1.76, 1.91, d));
        Color ring = mix({21, 54, 84}, band, sun);
        double wave = cos(5 * atan2(Y / tilt, X) - c.phase + 9 * d);
        ring = ring * (1.04 + .08 * grain + .22 * sin(88 * d) + .058 * wave);
        col = mix(col, ring, unit(a * 1.35));
      }
      line[j] = col.to();
    }
  }
}

void ice(QPainter &p, const Camera &c) {
  // Sparse sunlit particles moving along the projected ring plane.
  p.save();
  p.translate(c.centre);
  p.rotate(-c.roll * 180 / Pi);
  double tilt = c.tilt();
  for (int i = 0; i < 860; i++) {
    double d = 1.39 + .65 * random01(23, i), t = tau * random01(17, i) + c.phase;
    P pt(d * cos(t), tilt * d * sin(t));
    if ((pt.y() < 0 && P::dotProduct(pt, pt) < 1) || (pt.x() > 0 && pt.y() > .04))
      continue;
    double flash = pow(unit(.5 + .5 * cos(i + c.phase * (2 + i % 4))), 9);
    double r = (.35 + .8 * flash) * c.radius / 386;
    p.setBrush(C(255, 239, 181, int(24 + 160 * flash)));
    p.drawEllipse(pt * c.radius, r, r);
  }
  p.restore();
}

class Scene {
  QImage bg = skyMap(), warm = satellite(true), cold = satellite(false);
  Clouds clouds;
  Rings rings;

public:
  QImage render(int h, const Camera &c) const {
    double scale = double(h) / height;
    QImage frame(h * 32 / 9, h, QImage::Format_RGB32);
    QPainter p(&frame);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.translate(frame.width() * .5, frame.height() * .5);
    p.scale(scale, scale);
    p.setPen(Qt::NoPen);
    p.save();
    p.translate(.17 * c.drift);
    double zoom = 1 + .09 * c.pull;
    p.scale(zoom, zoom);
    p.drawImage(R(-skyW * .5, -skyH * .5, skyW, skyH), bg);
    p.restore();
    stars(p, c);
    tracks(p, c);
    if (c.loop) {
      streak(p, (c.turns - .06) * 12, -910, -132, 706);
      streak(p, (c.turns - .35) * 15, 954, -103, 655);
      streak(p, (c.turns - .66) * 10, -343, 402, 760);
      streak(p, (c.turns - .85) * 14, -1790, 193, 765);
    } else {
      streak(p, (.69 - c.pull) * 2.1, -870, -139, 689);
      streak(p, (.23 - c.pull) * 6.8, 872, -153, 628);
    }
    moon(p, cold, P(-1110 - c.moonSpread, -221) + c.drift * .52, 45);
    moon(p, warm, P(1490 + c.moonSpread, 162) + c.drift * .85, 76);
    p.end();
    planet(frame, c, clouds, rings);
    p.begin(&frame);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.translate(frame.width() * .5, frame.height() * .5);
    p.scale(scale, scale);
    p.setPen(Qt::NoPen);
    ice(p, c);
    if (c.loop)
      moon(p, cold, c.nearMoon(), c.moonRadius());
    p.end();
    return frame;
  }
};
} // namespace

int main(int argc, char **argv) {
  if (argc == 2 && QString(argv[1]) == "--check-framing") {
    double margin = Camera(false, settle).margin16x10();
    for (int i = 0; i < 480; ++i)
      margin = std::min(margin, Camera(true, i / 30.).margin16x10());
    printf("Minimum 16:10 side margin at 1080p (Horizon at rest and Drift): %.1f px\n", margin);
    return margin < 40;
  }
  if (argc != 5) {
    fprintf(stderr, "usage: horizon intro|loop|unlock height fps frames (BGRA stream)\n"
                    "       horizon intro|loop|unlock height 0 seconds (PNG still)\n");
    return 1;
  }
  bool loop = QString(argv[1]) == "loop";
  bool unlock = QString(argv[1]) == "unlock";
  auto camera = [=](double seconds) {
    return unlock ? Camera::unlock(seconds) : Camera(loop, seconds);
  };
  int h = atoi(argv[2]), fps = atoi(argv[3]);
  if ((!loop && !unlock && QString(argv[1]) != "intro") || h <= 0 || h % 9 || fps < 0)
    return 1;
  Scene scene;
  if (!fps) {
    QFile f;
    if (!f.open(stdout, QIODevice::WriteOnly))
      return 1;
    return !scene.render(h, camera(atof(argv[4]))).save(&f, "PNG");
  }
  int count = atoi(argv[4]);
  for (int i = 0; i < count; i++) {
    QImage im = scene.render(h, camera(i / double(fps)));
    if (fwrite(im.bits(), 1, im.sizeInBytes(), stdout) != size_t(im.sizeInBytes()))
      return 1;
    if (i % fps == 0)
      fprintf(stderr, "%s %d / %d\n", argv[1], i, count);
  }
  return 0;
}
