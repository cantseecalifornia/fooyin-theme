#include "colorscheme.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>

namespace {
struct Lab
{
    double L{0};
    double a{0};
    double b{0};
};

double srgbToLinear(double c)
{
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double linearToSrgb(double c)
{
    c = std::clamp(c, 0.0, 1.0);
    return c <= 0.0031308 ? c * 12.92 : 1.055 * std::pow(c, 1.0 / 2.4) - 0.055;
}

const std::array<double, 256>& srgbTable()
{
    static const std::array<double, 256> table = [] {
        std::array<double, 256> t{};
        for(int i{0}; i < 256; ++i) {
            t[i] = srgbToLinear(i / 255.0);
        }
        return t;
    }();
    return table;
}

Lab toOklab(QRgb px)
{
    const auto& t   = srgbTable();
    const double r  = t[qRed(px)];
    const double g  = t[qGreen(px)];
    const double b  = t[qBlue(px)];
    const double l  = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    const double m  = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    const double s  = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
    return {0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
            1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
            0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s};
}

QRgb fromOklab(const Lab& c)
{
    const double l_ = c.L + 0.3963377774 * c.a + 0.2158037573 * c.b;
    const double m_ = c.L - 0.1055613458 * c.a - 0.0638541728 * c.b;
    const double s_ = c.L - 0.0894841775 * c.a - 1.2914855480 * c.b;
    const double l  = l_ * l_ * l_;
    const double m  = m_ * m_ * m_;
    const double s  = s_ * s_ * s_;
    const double r  = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s;
    const double g  = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s;
    const double b  = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s;
    const auto ch   = [](double v) {
        return std::clamp(static_cast<int>(std::lround(linearToSrgb(v) * 255.0)), 0, 255);
    };
    return qRgb(ch(r), ch(g), ch(b));
}

double dist2(const Lab& x, const Lab& y)
{
    const double dL = x.L - y.L;
    const double da = x.a - y.a;
    const double db = x.b - y.b;
    return dL * dL + da * da + db * db;
}
} // namespace

namespace Fooyin::Georgia {
std::vector<SchemeColour> extractColourScheme(const QImage& source, int maxCount, double minChroma)
{
    if(source.isNull() || maxCount <= 0) {
        return {};
    }

    constexpr int SampleSize = 96;
    QImage img = source.convertToFormat(QImage::Format_ARGB32);
    if(img.width() > SampleSize || img.height() > SampleSize) {
        img = img.scaled(SampleSize, SampleSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    std::vector<Lab> pixels;
    pixels.reserve(static_cast<size_t>(img.width()) * img.height());
    for(int y{0}; y < img.height(); ++y) {
        const auto* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for(int x{0}; x < img.width(); ++x) {
            if(qAlpha(line[x]) >= 128) {
                pixels.push_back(toOklab(line[x]));
            }
        }
    }
    if(pixels.empty()) {
        return {};
    }

    const int k = std::min<int>(maxCount, static_cast<int>(pixels.size()));
    std::mt19937 rng{0x6e6f7267}; // deterministic: same cover -> same palette
    std::vector<Lab> centres;
    centres.reserve(k);

    // k-means++ seeding. The first centre is the first pixel meeting the chroma requirement.
    size_t first{0};
    if(minChroma > 0.0) {
        for(size_t i{0}; i < pixels.size(); ++i) {
            if(std::hypot(pixels[i].a, pixels[i].b) >= minChroma) {
                first = i;
                break;
            }
        }
    }
    else {
        first = std::uniform_int_distribution<size_t>{0, pixels.size() - 1}(rng);
    }
    centres.push_back(pixels[first]);

    std::vector<double> nearest(pixels.size(), std::numeric_limits<double>::max());
    while(static_cast<int>(centres.size()) < k) {
        double total{0};
        for(size_t i{0}; i < pixels.size(); ++i) {
            nearest[i] = std::min(nearest[i], dist2(pixels[i], centres.back()));
            total += nearest[i];
        }
        if(total <= 0.0) {
            break; // fewer distinct colours than clusters
        }
        double pick = std::uniform_real_distribution<double>{0.0, total}(rng);
        size_t chosen{pixels.size() - 1};
        for(size_t i{0}; i < pixels.size(); ++i) {
            pick -= nearest[i];
            if(pick <= 0.0) {
                chosen = i;
                break;
            }
        }
        centres.push_back(pixels[chosen]);
    }

    // Lloyd iterations
    std::vector<int> assignment(pixels.size(), -1);
    std::vector<int> counts(centres.size(), 0);
    for(int iter{0}; iter < 30; ++iter) {
        bool changed{false};
        for(size_t i{0}; i < pixels.size(); ++i) {
            int best{0};
            double bestD{std::numeric_limits<double>::max()};
            for(size_t c{0}; c < centres.size(); ++c) {
                const double d = dist2(pixels[i], centres[c]);
                if(d < bestD) {
                    bestD = d;
                    best  = static_cast<int>(c);
                }
            }
            if(assignment[i] != best) {
                assignment[i] = best;
                changed       = true;
            }
        }

        std::vector<Lab> sums(centres.size());
        std::fill(counts.begin(), counts.end(), 0);
        for(size_t i{0}; i < pixels.size(); ++i) {
            auto& s = sums[assignment[i]];
            s.L += pixels[i].L;
            s.a += pixels[i].a;
            s.b += pixels[i].b;
            ++counts[assignment[i]];
        }
        for(size_t c{0}; c < centres.size(); ++c) {
            if(counts[c] > 0) {
                centres[c] = {sums[c].L / counts[c], sums[c].a / counts[c], sums[c].b / counts[c]};
            }
        }
        if(!changed) {
            break;
        }
    }

    std::vector<SchemeColour> result;
    const auto total = static_cast<double>(pixels.size());
    for(size_t c{0}; c < centres.size(); ++c) {
        if(counts[c] > 0) {
            result.push_back({fromOklab(centres[c]), counts[c] / total});
        }
    }
    std::ranges::sort(result, [](const auto& x, const auto& y) { return x.frequency > y.frequency; });
    return result;
}
} // namespace Fooyin::Georgia
