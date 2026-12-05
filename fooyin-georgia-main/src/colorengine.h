#pragma once

#include "colorscheme.h"

#include <QColor>
#include <QHash>
#include <QJSEngine>
#include <QString>
#include <QVariantMap>

#include <memory>
#include <vector>

namespace Fooyin::Georgia {
struct Palette
{
    QHash<QString, QColor> gr; // grCol.*  (main UI)
    QHash<QString, QColor> pl; // pl.col.* (playlist)
    QHash<QString, QColor> lib; // lib.ui.col.* (library)

    [[nodiscard]] QColor g(const QString& key, const QColor& fallback = Qt::magenta) const
    {
        return gr.value(key, fallback);
    }
    [[nodiscard]] QColor p(const QString& key, const QColor& fallback = Qt::magenta) const
    {
        return pl.value(key, fallback);
    }
    [[nodiscard]] QColor l(const QString& key, const QColor& fallback = Qt::magenta) const
    {
        return lib.value(key, fallback);
    }
};

/*!
 * Runs the original Georgia-ReBORN colour engine (embedded JS) inside a QJSEngine.
 * Must be used from the GUI thread.
 */
class ColorEngine
{
public:
    ColorEngine();

    [[nodiscard]] bool isValid() const;
    [[nodiscard]] QString errorString() const;

    //! settings: grSet overrides (theme, style flags, themeBrightness)
    Palette compute(const std::vector<SchemeColour>& scheme, bool playing, const QVariantMap& settings = {});

private:
    std::unique_ptr<QJSEngine> m_engine;
    QJSValue m_compute;
    QString m_error;
};
} // namespace Fooyin::Georgia
