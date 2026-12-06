#include "backdropwidget.h"

#include "georgiatheme.h"

#include <QPainter>
#include <QVariantAnimation>
#include <QWidget>

using namespace Qt::StringLiterals;

namespace {
// The backdrop is a very soft blur, so a tiny source image is enough: stretching it is the blur.
constexpr int BlurSource   = 24;
constexpr int BlurTiny     = 12;
constexpr int BlurRestored = 48;
// Darken the cover so white text stays readable even on a bright album cover.
constexpr int BackdropDim  = 150;
constexpr int FadeDuration = 350;
} // namespace

namespace Fooyin::Georgia {
Backdrop::Backdrop(GeorgiaTheme* theme, QObject* parent)
    : QObject{parent}
    , m_theme{theme}
{
    m_fade = new QVariantAnimation(this);
    m_fade->setDuration(FadeDuration);
    m_fade->setStartValue(0.0);
    m_fade->setEndValue(1.0);
    m_fade->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_fadeProgress = value.toDouble();
        emit changed();
    });
    QObject::connect(m_fade, &QVariantAnimation::finished, this, [this]() {
        m_previous = {};
        m_fadeProgress = 1.0;
        emit changed();
    });
}

QPixmap Backdrop::blur(const QPixmap& cover)
{
    if(cover.isNull()) {
        return {};
    }
    // Downscale hard and upscale smoothly: the same cheap blur the lyrics panel uses.
    const QImage small = cover.toImage().scaled(BlurSource, BlurSource, Qt::KeepAspectRatioByExpanding,
                                               Qt::SmoothTransformation);
    const QImage tiny  = small.scaled(BlurTiny, BlurTiny, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                            .scaled(BlurRestored, BlurRestored, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return QPixmap::fromImage(tiny);
}

void Backdrop::refresh()
{
    const QPixmap next = blur(m_theme->cover());
    if(next.isNull()) {
        m_fade->stop();
        m_previous     = {};
        m_fadeProgress = 1.0;
        if(!m_blurred.isNull()) {
            m_blurred = {};
            emit changed();
        }
        return;
    }
    // First cover (or a resize-independent rebuild): no crossfade, there is nothing to fade from.
    m_previous = m_blurred.isNull() ? QPixmap{} : m_blurred;
    m_blurred  = next;
    if(m_previous.isNull()) {
        m_fadeProgress = 1.0;
        emit changed();
        return;
    }
    m_fade->stop();
    m_fade->start();
    emit changed();
}

void Backdrop::paintBand(QPainter& p, QWidget* widget, const QPixmap& blurred, double opacity) const
{
    if(blurred.isNull() || opacity <= 0.0) {
        return;
    }
    QWidget* window = widget->window();
    if(!window) {
        window = widget;
    }
    const QSize windowSize = window->size();
    if(windowSize.isEmpty()) {
        return;
    }
    // The widget's top-left corner in window coordinates: each panel paints its own band of the
    // one window-wide backdrop.
    const QPoint origin = widget->mapTo(window, QPoint{0, 0});
    const QRectF target{static_cast<double>(-origin.x()), static_cast<double>(-origin.y()),
                        static_cast<double>(windowSize.width()), static_cast<double>(windowSize.height())};
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setOpacity(opacity);
    p.drawPixmap(target, blurred, QRectF{blurred.rect()});
    p.restore();
}

void Backdrop::paint(QPainter& p, QWidget* widget) const
{
    if(m_blurred.isNull()) {
        // No cover yet: fall back to the panel colour so the layout still reads as one surface.
        p.fillRect(widget->rect(), m_theme->palette().g(u"bg"_s));
        return;
    }

    p.fillRect(widget->rect(), QColor{0, 0, 0}); // base under the crossfade
    if(!m_previous.isNull() && m_fadeProgress < 1.0) {
        // Old backdrop fully opaque, then the new one fades in over it: a clean crossfade.
        paintBand(p, widget, m_previous, 1.0);
    }
    paintBand(p, widget, m_blurred, m_previous.isNull() ? 1.0 : m_fadeProgress);

    // Dim the whole window evenly, so neighbouring panels never show a seam.
    p.fillRect(widget->rect(), QColor{0, 0, 0, BackdropDim});
}
} // namespace Fooyin::Georgia
