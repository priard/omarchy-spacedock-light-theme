// Liftoff daylight print pass. All measurements are in final panorama pixels.
#include <QImage>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

namespace {
QImage read(const char *path) {
  QImage image(path);
  if (image.isNull()) {
    std::fprintf(stderr, "Cannot read %s\n", path);
    std::exit(1);
  }
  return image.convertToFormat(QImage::Format_RGB32);
}

QImage lowPass(const QImage &image, int block) {
  return image.scaled(image.size() / block, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
      .scaled(image.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

double feather(int distance, int width) {
  double t = std::clamp(double(distance) / width, 0., 1.);
  return t * t * (3 - 2 * t);
}

// Keep the broad gradients of the original sky across each painted insert.
// Match colour at low frequency only, leaving the finer brushwork intact.
void insert(QImage &base, QRect rect, const char *path, int margin) {
  QImage art = read(path).scaled(rect.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
  QImage reference = lowPass(base.copy(rect), 64);
  QImage wash = lowPass(art, 64);
  for (int y = 0; y < rect.height(); ++y) {
    auto line = reinterpret_cast<QRgb *>(base.scanLine(y + rect.y())) + rect.x();
    for (int x = 0; x < rect.width(); ++x) {
      double alpha = feather(std::min(x, rect.width() - 1 - x), margin) *
                     feather(std::min(y, rect.height() - 1 - y), margin);
      QRgb original = line[x], ink = art.pixel(x, y);
      QRgb target = reference.pixel(x, y), colour = wash.pixel(x, y);
      auto blend = [&](int (*channel)(QRgb)) {
        double shift = std::clamp(channel(target) - channel(colour), -10, 10);
        return std::clamp(
            int(std::round(std::lerp(double(channel(original)), channel(ink) + shift, alpha))), 0,
            255);
      };
      line[x] = qRgb(blend(qRed), blend(qGreen), blend(qBlue));
    }
  }
}

// A fixed negative at two scales. The same exposure variation drives all
// channels. Ease off near black and near the hot exhaust to keep the hues.
void print(QImage &frame, double amount) {
  QImage soft = lowPass(frame, 5);
  std::mt19937 engine(1969);
  std::normal_distribution<float> normal;
  const int w = frame.width(), h = frame.height();
  std::vector<float> noise((w + 2) * (h + 2));
  for (auto &value : noise)
    value = normal(engine);
  for (int y = 0; y < h; ++y) {
    auto line = reinterpret_cast<QRgb *>(frame.scanLine(y));
    for (int x = 0; x < w; ++x) {
      const auto *p = noise.data() + (y + 1) * (w + 2) + x + 1;
      double grain = .77 * p[0] + .29 * (p[1] + p[-1] + p[w + 2] + p[-w - 2]) +
                     .13 * (p[w + 1] + p[w + 3] + p[-w - 1] + p[-w - 3]);
      QRgb colour = line[x];
      double luma = qGray(colour) / 255.;
      double contrast = std::clamp(.19 * (qGray(colour) - qGray(soft.pixel(x, y))), -5., 5.);
      double delta = contrast + amount * grain * (1.9 + 14 * luma * (1 - luma));
      auto expose = [&](int v) {
        double gain = std::min({1., v / 14., (255 - v) / 14.});
        return std::clamp(int(std::round(v + gain * delta)), 0, 255);
      };
      line[x] = qRgb(expose(qRed(colour)), expose(qGreen(colour)), expose(qBlue(colour)));
    }
  }
}
} // namespace

int main(int argc, char **argv) {
  if (argc != 4) {
    std::fprintf(stderr, "Usage: liftoff input.png grain output.png\n");
    return 1;
  }
  QImage frame = read(argv[1]);
  if (frame.size() == QSize(7680, 2160)) {
    insert(frame, {3950, 302, 1450, 1500}, "artwork/liftoff/launch-wide.png", 95);
    insert(frame, {0, 1170, 1100, 580}, "artwork/liftoff/tracking.png", 95);
  } else {
    return 1;
  }
  print(frame, std::stod(argv[2]));
  return !frame.save(argv[3]);
}
