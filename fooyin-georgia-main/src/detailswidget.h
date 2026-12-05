#pragma once

#include <gui/fywidget.h>

#include <QBasicTimer>
#include <QElapsedTimer>
#include <QPixmap>

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's Details panel (gr-details.js): metadata grid on the left, album art on the right.
 */
class DetailsWidget : public FyWidget
{
    Q_OBJECT

public:
    explicit DetailsWidget(GeorgiaTheme* theme, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;
    [[nodiscard]] QRect artRect() const
    {
        return m_artRect;
    }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    struct GridRow
    {
        QString label;
        QString value;
        QString logo;        // resource path of a codec/channel logo or release flag
        bool logoOnly{false};
    };

    void updateArt();
    void updateDiscArt();
    void updateSpin();
    void renderStatic(QPainter& p);
    void invalidateStatic();
    [[nodiscard]] QImage findDiscArtImage() const;
    [[nodiscard]] std::vector<GridRow> gridRows() const;
    void drawTimeline(QPainter& p, const QRectF& rect);

    GeorgiaTheme* m_theme;
    QRect m_artRect;
    QPixmap m_scaled;
    QRect m_discRect;
    QPixmap m_disc;        // disc art (cd.png, or the CD stub with the cover printed on it)
    QPixmap m_discShadow;  // blurred shadow drawn under the disc
    QPoint m_shadowOffset;
    QString m_discSourceKey;
    QImage m_discSource;
    QBasicTimer m_spinTimer;  // frame timer at the screen refresh rate
    QElapsedTimer m_spinClock; // angle follows wall time, so late frames don't slow the disc
    double m_spinBaseAngle{0};
    double m_discAngle{0};
    QPixmap m_static; // everything except the disc and the cover on top of it
    bool m_staticValid{false};
};
} // namespace Fooyin::Georgia
