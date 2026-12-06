#pragma once

#include <gui/fywidget.h>

#include <QPixmap>

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's big album art (MainUI.drawAlbumArt / drawNoAlbumArt / drawPauseBtn),
 * drawn in the left half of the Default layout.
 */
class ArtworkWidget : public FyWidget
{
    Q_OBJECT

public:
    explicit ArtworkWidget(GeorgiaTheme* theme, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;
    [[nodiscard]] QRect artRect() const
    {
        return m_artRect;
    }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    void updateScaled();

    GeorgiaTheme* m_theme;
    QRect m_artRect;
    QPixmap m_scaled;
    bool m_pressOnArt{false};
    //! compact layout: the cover fills the panel with a margin and rounded corners
    [[nodiscard]] bool compact() const;
};
} // namespace Fooyin::Georgia
