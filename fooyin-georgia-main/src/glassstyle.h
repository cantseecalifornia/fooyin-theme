#pragma once

#include <QColor>

namespace Fooyin::Georgia::Glass {
//! The compact ("glass") layout paints light text and accents on top of the one shared blurred
//! backdrop (see Backdrop), so every panel takes its colours from here: Lyrics, Library,
//! Biography, Details and the Library Explorer stay visually identical and cannot drift apart.

//! main text
[[nodiscard]] inline QColor text()
{
    return QColor{245, 247, 250};
}

//! secondary text (artist, captions)
[[nodiscard]] inline QColor secondaryText()
{
    return QColor{168, 180, 196};
}

//! muted text (counts, sub-labels)
[[nodiscard]] inline QColor mutedText()
{
    return QColor{120, 132, 148};
}

//! separator line
[[nodiscard]] inline QColor line()
{
    return QColor{255, 255, 255, 40};
}

//! hovered row background
[[nodiscard]] inline QColor hover()
{
    return QColor{255, 255, 255, 22};
}

//! scrollbar thumb
[[nodiscard]] inline QColor scrollbar()
{
    return QColor{255, 255, 255, 70};
}

//! selected and now playing rows: the cover's accent at alpha 60
[[nodiscard]] inline QColor rowAccent(const QColor& accent)
{
    QColor colour{accent};
    colour.setAlpha(60);
    return colour;
}
} // namespace Fooyin::Georgia::Glass
