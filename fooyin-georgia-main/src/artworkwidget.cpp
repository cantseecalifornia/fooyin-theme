#include "artworkwidget.h"

#include "georgiatheme.h"

#include <core/player/playercontroller.h>

#include <QFile>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QTimer>
#include <QPainter>
#include <QPainterPath>

using namespace Qt::StringLiterals;

namespace Fooyin::Georgia {
ArtworkWidget::ArtworkWidget(GeorgiaTheme* theme, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(100, 100);

    QObject::connect(m_theme, &GeorgiaTheme::coverChanged, this, [this]() {
        updateScaled();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme->player(), &PlayerController::playStateChanged, this, qOverload<>(&QWidget::update));

#ifdef GEORGIA_DEV_HOOKS // headless test hooks (cmake -DGEORGIA_DEV_HOOKS=ON)
    // Development aid: GEORGIA_SNAPSHOT=/path/file.png periodically renders the whole window to a file
    // (used with QT_QPA_PLATFORM=offscreen for headless visual checks).
    if(const QString snapshot = qEnvironmentVariable("GEORGIA_SNAPSHOT"); !snapshot.isEmpty()) {
        auto* timer = new QTimer(this);
        QObject::connect(timer, &QTimer::timeout, this, [this, snapshot]() {
            QWidget* win = window();
            const QStringList dims = qEnvironmentVariable("GEORGIA_SNAPSHOT_SIZE").split(u'x');
            if(dims.size() == 2) {
                const QSize size{dims[0].toInt(), dims[1].toInt()};
                if(size.isValid() && win->size() != size) {
                    win->resize(size);
                }
            }
            const QString tmp = snapshot + u".tmp.png"_s;
            if(win->grab().save(tmp)) {
                QFile::remove(snapshot);
                QFile::rename(tmp, snapshot);
            }
        });
        timer->start(1000);
    }
#endif
}

QString ArtworkWidget::name() const
{
    return u"Georgia Album Art"_s;
}

QString ArtworkWidget::layoutName() const
{
    return u"GeorgiaArtwork"_s;
}

void ArtworkWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    updateScaled();
}

// albumArtCycleMouseWheel: cycle the album folder images over the art
void ArtworkWidget::wheelEvent(QWheelEvent* event)
{
    if(m_artRect.contains(event->position().toPoint()) && event->angleDelta().y() != 0) {
        m_theme->cycleAlbumArt(event->angleDelta().y() > 0 ? 1 : -1);
        event->accept();
        return;
    }
    FyWidget::wheelEvent(event);
}

void ArtworkWidget::mousePressEvent(QMouseEvent* event)
{
    m_pressOnArt = event->button() == Qt::LeftButton && m_artRect.contains(event->position().toPoint());
    if(!m_pressOnArt) {
        FyWidget::mousePressEvent(event);
    }
}

void ArtworkWidget::mouseReleaseEvent(QMouseEvent* event)
{
    // A single click on the album art toggles play/pause
    if(m_pressOnArt && event->button() == Qt::LeftButton && m_artRect.contains(event->position().toPoint())) {
        m_pressOnArt = false;
        m_theme->player()->playPause();
        return;
    }
    m_pressOnArt = false;
    FyWidget::mouseReleaseEvent(event);
}

void ArtworkWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    // The second click of a quick double click arrives as a double-click event: handle it as a
    // normal press, so that every click toggles play/pause on release.
    mousePressEvent(event);
}

// MainUI.setAlbumArtScaleFactor / setAlbumArtSize / setAlbumArtPosition for the Default layout
// with the playlist shown: the album art panel is the left half of the window.
void ArtworkWidget::updateScaled()
{
    const QPixmap& cover = m_theme->cover();
    m_scaled  = {};
    m_artRect = {};
    if(cover.isNull() || width() <= 0 || height() <= 0) {
        return;
    }

    const double dpr   = devicePixelRatioF();
    const double maxW  = width();
    const double maxH  = height();
    const double imgW  = cover.width() / cover.devicePixelRatio();
    const double imgH  = cover.height() / cover.devicePixelRatio();
    // Georgia crops the art to fill the panel when maximised ('cropped'); any other window shape
    // leaves bands around it. Fill always, so the art follows the window size.
    const bool maximised = true;

    QRectF source{0, 0, static_cast<double>(cover.width()), static_cast<double>(cover.height())};
    int w{0};
    int h{0};

    if(maximised) {
        // albumArtScale 'cropped': fill the panel and crop the overflow
        const double widthScale  = maxW / imgW;
        const double heightScale = maxH / imgH;
        if(imgW * heightScale >= maxW) {
            const double cropW = (imgW * heightScale - maxW) / heightScale;
            source.adjust(cropW / 2 * cover.devicePixelRatio(), 0, -cropW / 2 * cover.devicePixelRatio(), 0);
            w = static_cast<int>(std::min(std::floor((imgW - cropW) * heightScale), maxW));
            h = static_cast<int>(std::min(std::floor(imgH * heightScale), maxH));
        }
        else {
            const double cropH = (imgH * widthScale - maxH) / widthScale;
            source.adjust(0, cropH / 2 * cover.devicePixelRatio(), 0, -cropH / 2 * cover.devicePixelRatio());
            w = static_cast<int>(std::min(std::floor(imgW * widthScale), maxW));
            h = static_cast<int>(std::min(std::floor((imgH - cropH) * widthScale), maxH));
        }
    }
    else {
        const double scaleFactor = std::min(maxW / imgW, maxH / imgH);
        w                        = static_cast<int>(std::floor(imgW * scaleFactor));
        h                        = static_cast<int>(std::floor(imgH * scaleFactor));
    }

    // albumArtAlign 'right': hug the panel boundary
    const int x = static_cast<int>(maxW) - w;
    int y{0};
    if(h < maxH - 1) {
        // Restricted by width: centre vertically, but never lower than SCALE(150) + 10 from the window top
        // (window top = top menu bar, SCALE(40) above this panel).
        const int centreY = static_cast<int>(std::floor(maxH / 2 - h / 2.0));
        y                 = std::min(centreY, static_cast<int>(m_theme->scale(150) + 10 - m_theme->scale(40)));
        y                 = std::max(0, y);
    }
    m_artRect = {x, y, w, h};

    const QPixmap cropped = cover.copy(source.toRect());
    m_scaled = cropped.scaled(QSize{w, h} * dpr, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_scaled.setDevicePixelRatio(dpr);
}

void ArtworkWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p{this};
    const Palette& pal  = m_theme->palette();
    const bool playing  = m_theme->isPlaying();
    const QColor mainBg = pal.g(u"bg"_s);
    const QColor plBg   = pal.p(u"bg"_s);

    // * MAIN BACKGROUND * //
    p.fillRect(rect(), mainBg);

    if(!playing) {
        // nothing but the background and the panel shadow while stopped
    }
    else if(!m_scaled.isNull()) {
        // * ALBUM ART BACKGROUND (albumArtBg 'left') * //
        p.fillRect(QRect{0, 0, m_artRect.x(), height()}, plBg);
        p.drawPixmap(m_artRect.topLeft(), m_scaled);

        // * ALBUM ART SHADOWS * //
        const QColor shadow  = pal.g(u"shadow"_s, QColor{0, 0, 0, 40});
        const int shadowW    = m_artRect.right() + 1;
        const int bottomH    = m_theme->scaleI(5);
        const int topH       = m_theme->resolution() == GeorgiaTheme::Res::UHD ? 10 : 6;
        auto transparent     = shadow;
        transparent.setAlpha(0);
        if(m_artRect.top() >= topH) {
            QLinearGradient top{0, static_cast<double>(m_artRect.top() - topH), 0, static_cast<double>(m_artRect.top())};
            top.setColorAt(0, transparent);
            top.setColorAt(1, shadow);
            p.fillRect(QRect{0, m_artRect.top() - topH, shadowW, topH}, top);
        }
        if(m_artRect.bottom() + bottomH < height()) {
            const int by = m_artRect.bottom();
            QLinearGradient bottom{0, static_cast<double>(by), 0, static_cast<double>(by + bottomH)};
            bottom.setColorAt(0, shadow);
            bottom.setColorAt(1, transparent);
            p.fillRect(QRect{0, by, shadowW, bottomH}, bottom);
        }
    }
    else {
        // * NO ALBUM ART STUB * //
        p.fillRect(rect(), plBg);
        const QFont stubFont = m_theme->symbols(160);
        p.setFont(stubFont);
        p.setPen(pal.g(u"noAlbumArtStub"_s, QColor{120, 120, 120}));
        const QFontMetricsF fm{stubFont};
        const double topMenu      = m_theme->scale(40);
        const double symbolHeight = height() + fm.height() * 0.5 - m_theme->scale(14);
        p.drawText(QRectF{0, -topMenu, static_cast<double>(width()), symbolHeight + 0},
                   Qt::AlignCenter, QString{QChar{0xF001}});
    }

    // * PANEL MIDDLE SHADOW (left of the playlist panel) * //
    {
        const QColor middle = pal.g(u"middleShadow"_s, QColor{0, 0, 0, 40});
        auto transparent    = middle;
        transparent.setAlpha(0);
        constexpr int ShadowW = 4;
        QLinearGradient grad{static_cast<double>(width() - ShadowW), 0, static_cast<double>(width()), 0};
        grad.setColorAt(0, transparent);
        grad.setColorAt(1, middle);
        p.fillRect(QRect{width() - ShadowW, 0, ShadowW, height()}, grad);
    }

    // * PAUSE BUTTON * //
    if(playing && m_theme->player()->playState() == Player::PlayState::Paused) {
        const QRect area   = m_scaled.isNull() ? rect() : m_artRect;
        const double size  = m_theme->scale(100);
        const double x     = std::round(area.center().x() + 0.5 - size / 2);
        const double y     = std::round(area.center().y() + 0.5 - size / 2);
        const double radius = size * 0.1;
        const double barW  = size * 0.12;
        const double barH  = size * 0.5;
        const double barY  = y + size * 0.25;
        const double border = m_theme->scale(2);

        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath box;
        box.addRoundedRect(QRectF{x, y, size, size}, radius, radius);
        p.fillPath(box, QColor{0, 0, 0, 150});
        p.setPen(QPen{QColor{128, 128, 128, 60}, border});
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF{x + border / 2, y + border / 2, size - border, size - border}, radius, radius);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor{255, 255, 255, 160});
        p.drawRoundedRect(QRectF{x + size * 0.26, barY, barW, barH}, 2, 2);
        p.drawRoundedRect(QRectF{x + size * 0.62, barY, barW, barH}, 2, 2);
    }
}
} // namespace Fooyin::Georgia
