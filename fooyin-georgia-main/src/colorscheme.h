#pragma once

#include <QImage>
#include <QRgb>

#include <vector>

namespace Fooyin::Georgia {
struct SchemeColour
{
    QRgb colour;
    double frequency;
};

/*!
 * Dominant colour extraction equivalent to JSplitter's GdiBitmap.GetColourSchemeJSONV2:
 * k-means++ clustering in Oklab space on a downscaled copy of the image.
 * Result is sorted by frequency (descending).
 */
std::vector<SchemeColour> extractColourScheme(const QImage& image, int maxCount = 14, double minChroma = 0.0);
} // namespace Fooyin::Georgia
