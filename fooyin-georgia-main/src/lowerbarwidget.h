#pragma once

#include <gui/fywidget.h>

#include <QBasicTimer>
#include <QVariantAnimation>

#include <array>

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's lower bar (MainUI.drawLowerBar): artist/title, playback time, progress bar,
 * transport buttons and the auto-hiding volume bar.
 */
class LowerBarWidget : public FyWidget
{
    Q_OBJECT

public:
    explicit LowerBarWidget(GeorgiaTheme* theme, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    enum Btn : uint8_t
    {
        Stop = 0,
        Prev,
        PlayPause,
        Next,
        PlaybackOrder,
        Volume,
        Count
    };
    struct Button
    {
        QRectF rect;
        int state{0}; // 0 default, 1 hovered, 2 down (Georgia ButtonState)
        int hoverAlpha{0};
        int downAlpha{0};
    };
    struct Metrics
    {
        double edgeMargin{40};
        double lowerBarHeight{120};
        double textMargin{15};
        double seekbarX{40};
        double seekbarY{80};
        double seekbarW{0};
        double seekbarH{12};
        double btnSize{32};
        double btnSpacing{5};
        double btnY{0};
        QRectF volumeBar;
    };

    void updateFixedHeight();
    void layoutButtons();
    [[nodiscard]] Metrics metrics() const;
    void drawButton(QPainter& p, int index, const QString& icon);
    void setButtonState(int index, int state);
    [[nodiscard]] int buttonAt(const QPointF& pos) const;
    [[nodiscard]] bool inSeekbar(const QPointF& pos) const;
    [[nodiscard]] bool inVolumeBar(const QPointF& pos) const;
    void seekTo(double x);
    void setVolumeFromX(double x);
    void triggerButton(int index);
    [[nodiscard]] QString timeText() const;

    GeorgiaTheme* m_theme;
    std::array<Button, Btn::Count> m_buttons;
    int m_pressedButton{-1};
    QBasicTimer m_alphaTimer;
    bool m_seeking{false};
    bool m_volumeDrag{false};
    bool m_showVolumeBar{false};      // toggled by the volume button only
    double m_volumeReveal{0};         // 0..1 slide-in progress
    QVariantAnimation* m_volumeAnim{nullptr};
    bool m_showRemaining{false};
    uint64_t m_position{0};
    uint64_t m_seekPreview{0};
};
} // namespace Fooyin::Georgia
