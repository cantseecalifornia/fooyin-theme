#pragma once

#include <QObject>
#include <QPixmap>

class QPainter;
class QWidget;
class QVariantAnimation;

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * The compact layout's blurred album-art backdrop.
 *
 * One tiny, heavily blurred and darkened copy of the cover is stretched across the whole window.
 * Every panel paints its own band of that one image, so the top menu, the main panel and the lower
 * bar can stay the separate widgets of the fooyin layout instead of needing a container widget.
 * The blur is computed once per cover change (then it is only re-stretched), and the track change
 * crossfades from the previous backdrop.
 */
class Backdrop : public QObject
{
    Q_OBJECT

public:
    explicit Backdrop(GeorgiaTheme* theme, QObject* parent = nullptr);

    //! recomputes the blur from the current cover and crossfades from the previous one
    void refresh();
    //! paints this widget's band of the window-wide backdrop
    void paint(QPainter& p, QWidget* widget) const;

Q_SIGNALS:
    //! the backdrop changed and every panel should repaint
    void changed();

private:
    [[nodiscard]] static QPixmap blur(const QPixmap& cover);
    void paintBand(QPainter& p, QWidget* widget, const QPixmap& blurred, double opacity) const;

    GeorgiaTheme* m_theme;
    QPixmap m_blurred;
    QPixmap m_previous;
    QVariantAnimation* m_fade{nullptr};
    double m_fadeProgress{1.0};
};
} // namespace Fooyin::Georgia
