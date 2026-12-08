#include "detailswidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"
#include "glassstyle.h"

#include <core/player/playercontroller.h>
#include <core/track.h>

#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontMetricsF>
#include <QHash>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QStringList>
#include <QTextLayout>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScreen>
#include <QTimerEvent>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace Qt::StringLiterals;

namespace {
const QString MiddleDot{u" · "_s};

// DateDiff: "1y 2m 3d" between a date and now
QString ageString(const QDate& date)
{
    const QDate today = QDate::currentDate();
    if(!date.isValid() || date > today) {
        return {};
    }
    int years  = today.year() - date.year();
    int months = today.month() - date.month();
    int days   = today.day() - date.day();
    if(days < 0) {
        --months;
        days += date.addMonths(months + years * 12).daysInMonth();
    }
    if(months < 0) {
        --years;
        months += 12;
    }
    QStringList parts;
    if(years > 0) {
        parts << u"%1y"_s.arg(years);
    }
    if(months > 0) {
        parts << u"%1m"_s.arg(months);
    }
    if(days > 0) {
        parts << u"%1d"_s.arg(days);
    }
    return parts.join(u' ');
}

QString dateWithAge(uint64_t msecs)
{
    if(msecs == 0) {
        return {};
    }
    const QDate date  = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(msecs)).date();
    const QString age = ageString(date);
    return date.toString(Qt::ISODate) + (age.isEmpty() ? QString{} : u" ("_s + age + u")"_s);
}

// Compact grid (details-ref.jpg): dates are plain YYYY-MM-DD, without the age in brackets
QString compactDate(uint64_t msecs)
{
    if(msecs == 0) {
        return {};
    }
    return QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(msecs)).date().toString(Qt::ISODate);
}

// Compact grid: the labels the reference shows; every other row keeps its existing label
QString compactLabel(const QString& label)
{
    static const QHash<QString, QString> labels{
        {u"Rel. Date"_s, u"Release date"_s},
        {u"Playing List"_s, u"Playing list"_s},
    };
    return labels.value(label, label);
}

// Compact header: wrap to at most maxLines, then elide the tail with an ellipsis
QString elideLines(const QFontMetricsF& fm, const QString& text, double w, int maxLines)
{
    const double limit = fm.lineSpacing() * maxLines;
    if(w <= 0 || fm.boundingRect(QRectF{0, 0, w, 10000}, Qt::TextWordWrap, text).height() <= limit) {
        return text;
    }
    int lo{0};
    int hi{static_cast<int>(text.size())};
    while(lo < hi) {
        const int mid      = (lo + hi + 1) / 2;
        const QString cand = text.left(mid) + u"…"_s;
        if(fm.boundingRect(QRectF{0, 0, w, 10000}, Qt::TextWordWrap, cand).height() <= limit) {
            lo = mid;
        }
        else {
            hi = mid - 1;
        }
    }
    return text.left(lo).trimmed() + u"…"_s;
}

QString joinMeta(const Fooyin::Track& t, const QString& tag)
{
    return t.metaValues(tag).join(MiddleDot);
}

// Play Count: tally marks "IIIII IIIII " for up to 30 plays, then the number
QString playCountTally(int count)
{
    if(count <= 0) {
        return {};
    }
    QString tally;
    if(count <= 30) {
        for(int i{0}; i < count / 5; ++i) {
            tally += u"IIIII "_s;
        }
        tally += QString{count % 5, u'I'};
        tally += u"   "_s;
    }
    return tally + QString::number(count);
}
// Details.loadGridCodecLogo: codec -> images/codec/<name>-<black|white>.png
QString codecLogoName(const Fooyin::Track& t)
{
    const QString codec  = t.codec().toLower();
    const QString format = t.extension().toLower();
    static const QHash<QString, QString> codecs{
        {u"aac"_s, u"aac"_s},           {u"ac3"_s, u"ac3"_s},         {u"e-ac3"_s, u"ac3"_s},
        {u"aiff"_s, u"pcm-aiff"_s},     {u"alac"_s, u"alac"_s},       {u"alaw"_s, u"alaw"_s},
        {u"amr"_s, u"amr"_s},           {u"ape"_s, u"ape"_s},         {u"monkey's audio"_s, u"ape"_s},
        {u"caf"_s, u"caf"_s},           {u"dts"_s, u"dts"_s},         {u"flac"_s, u"flac"_s},
        {u"gsm"_s, u"gsm"_s},           {u"la"_s, u"la"_s},           {u"mid"_s, u"mid"_s},
        {u"mlp"_s, u"mlp"_s},           {u"mod"_s, u"mod"_s},         {u"mp2"_s, u"mp2"_s},
        {u"mp3"_s, u"mp3"_s},           {u"mpc"_s, u"musepack"_s},    {u"musepack"_s, u"musepack"_s},
        {u"ofr"_s, u"ofr"_s},           {u"optimfrog"_s, u"ofr"_s},   {u"ogg"_s, u"ogg"_s},
        {u"vorbis"_s, u"ogg"_s},        {u"opus"_s, u"opus"_s},       {u"qoa"_s, u"qoa"_s},
        {u"shn"_s, u"shn"_s},           {u"shorten"_s, u"shn"_s},     {u"spx"_s, u"spx"_s},
        {u"speex"_s, u"spx"_s},         {u"tak"_s, u"tak"_s},         {u"tta"_s, u"tta"_s},
        {u"true audio"_s, u"tta"_s},    {u"usac"_s, u"usac"_s},       {u"wav"_s, u"pcm-wav"_s},
        {u"w64"_s, u"pcm-wav"_s},       {u"wma"_s, u"wma"_s},         {u"wv"_s, u"wavpack"_s},
        {u"wavpack"_s, u"wavpack"_s},   {u"m4a"_s, u"aac"_s},
    };
    if(codec.startsWith("dsd"_L1)) {
        return format == "iso"_L1 ? u"dsd-sacd"_s : u"dsd"_s;
    }
    if(codec.startsWith("dxd"_L1)) {
        return format == "iso"_L1 ? u"dsd-sacd"_s : u"dxd"_s;
    }
    if(codec.startsWith("pcm"_L1)) {
        return format == "aiff"_L1 ? u"pcm-aiff"_s : (format == "wav"_L1 || format == "w64"_L1) ? u"pcm-wav"_s : u"pcm"_s;
    }
    if(const auto it = codecs.constFind(codec); it != codecs.cend()) {
        return *it;
    }
    return codecs.value(format);
}

// Details.loadGridChannelLogo
QString channelLogoName(int channels)
{
    switch(channels) {
        case 1:
            return u"10_mono"_s;
        case 2:
            return u"20_stereo"_s;
        case 3:
            return u"30_center"_s;
        case 4:
            return u"40_quad"_s;
        case 5:
            return u"50_surround"_s;
        case 6:
            return u"51_surround"_s;
        case 7:
            return u"61_surround"_s;
        case 8:
            return u"71_surround"_s;
        case 10:
            return u"91_surround"_s;
        case 12:
            return u"111_surround"_s;
        default:
            return {};
    }
}


// Approximates GdiBitmap.StackBlur with three box-blur passes on the alpha channel
QImage blurAlpha(const QImage& source, int radius)
{
    QImage img = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if(radius < 1) {
        return img;
    }
    const int w = img.width();
    const int h = img.height();
    std::vector<int> buf(static_cast<size_t>(std::max(w, h)));
    for(int pass{0}; pass < 3; ++pass) {
        for(int y{0}; y < h; ++y) {
            auto* line = reinterpret_cast<QRgb*>(img.scanLine(y));
            for(int x{0}; x < w; ++x) {
                buf[x] = qAlpha(line[x]);
            }
            int sum{0};
            for(int x{-radius}; x <= radius; ++x) {
                sum += buf[std::clamp(x, 0, w - 1)];
            }
            for(int x{0}; x < w; ++x) {
                const int a = sum / (2 * radius + 1);
                line[x]     = qRgba(0, 0, 0, a);
                sum += buf[std::min(x + radius + 1, w - 1)] - buf[std::max(x - radius, 0)];
            }
        }
        for(int x{0}; x < w; ++x) {
            for(int y{0}; y < h; ++y) {
                buf[y] = qAlpha(reinterpret_cast<const QRgb*>(img.constScanLine(y))[x]);
            }
            int sum{0};
            for(int y{-radius}; y <= radius; ++y) {
                sum += buf[std::clamp(y, 0, h - 1)];
            }
            for(int y{0}; y < h; ++y) {
                const int a = sum / (2 * radius + 1);
                reinterpret_cast<QRgb*>(img.scanLine(y))[x] = qRgba(0, 0, 0, a);
                sum += buf[std::min(y + radius + 1, h - 1)] - buf[std::max(y - radius, 0)];
            }
        }
    }
    return img;
}
} // namespace

namespace Fooyin::Georgia {
DetailsWidget::DetailsWidget(GeorgiaTheme* theme, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    QObject::connect(m_theme, &GeorgiaTheme::coverChanged, this, [this]() {
        updateArt();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, [this]() {
        updateDiscArt();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, [this]() {
        updateDiscArt();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::spinDiscArtChanged, this, &DetailsWidget::updateSpin);
    QObject::connect(m_theme->player(), &PlayerController::playStateChanged, this, [this]() {
        updateSpin();
        invalidateStatic();
    });
    // compact mode and the backdrop crossfade both change the static layer (its background)
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, [this]() {
        // the cover and disc rectangles are computed by compactLayout(), so they must be redone too
        updateArt();
        update();
    });
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, &DetailsWidget::invalidateStatic);
}

QString DetailsWidget::name() const
{
    return u"Georgia Details"_s;
}

QString DetailsWidget::layoutName() const
{
    return u"GeorgiaDetails"_s;
}

// spinDiscArt: 72 frames per turn (spinDiscArtImageCount), redrawn every 75ms, only while playing
void DetailsWidget::updateSpin()
{
    const bool spin = m_theme->spinDiscArt() && isVisible()
                   && m_theme->player()->playState() == Player::PlayState::Playing;
    if(spin && !m_spinTimer.isActive()) {
        const QScreen* scr = screen();
        const double hz    = scr ? scr->refreshRate() : 60.0;
        const int interval = std::max(4, static_cast<int>(std::floor(1000.0 / std::clamp(hz, 30.0, 165.0))));
        m_spinBaseAngle    = m_discAngle;
        m_spinClock.start();
        m_spinTimer.start(interval, Qt::PreciseTimer, this);
    }
    else if(!spin && m_spinTimer.isActive()) {
        m_spinTimer.stop();
    }
    if(!m_theme->spinDiscArt() && m_discAngle != 0) {
        m_discAngle = 0;
        update(m_discRect);
    }
}

void DetailsWidget::timerEvent(QTimerEvent* event)
{
    if(event->timerId() != m_spinTimer.timerId()) {
        FyWidget::timerEvent(event);
        return;
    }
    // Georgia's speed: 360/72 degrees every 75ms (~66.7 deg/s), but evaluated per screen frame
    constexpr double DegreesPerMs = (360.0 / 72.0) / 75.0;
    m_discAngle = std::fmod(m_spinBaseAngle + static_cast<double>(m_spinClock.elapsed()) * DegreesPerMs, 360.0);
    if(!m_disc.isNull()) {
        update(m_discRect.adjusted(-2, -2, 2, 2));
    }
}

void DetailsWidget::showEvent(QShowEvent* event)
{
    FyWidget::showEvent(event);
    updateSpin();
}

void DetailsWidget::hideEvent(QHideEvent* event)
{
    FyWidget::hideEvent(event);
    updateSpin();
}

void DetailsWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    updateArt();
}

// albumArtCycleMouseWheel: cycle the album folder images over the art
void DetailsWidget::wheelEvent(QWheelEvent* event)
{
    if(m_artRect.contains(event->position().toPoint()) && event->angleDelta().y() != 0) {
        m_theme->cycleAlbumArt(event->angleDelta().y() > 0 ? 1 : -1);
        event->accept();
        return;
    }
    FyWidget::wheelEvent(event);
}

void DetailsWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if(event->button() == Qt::LeftButton && m_artRect.contains(event->position().toPoint())) {
        m_theme->player()->playPause();
        return;
    }
    FyWidget::mouseDoubleClickEvent(event);
}

// setAlbumArtScaleFactor/Size/Position with displayDetails (no side panel): scale 0.75 of the width
void DetailsWidget::updateArt()
{
    m_staticValid = false;
    const QPixmap& cover = m_theme->cover();
    m_scaled             = {};
    m_artRect            = {};
    if(cover.isNull() || width() <= 0 || height() <= 0) {
        return;
    }
    const double ww   = width();
    const double maxH = height();
    const double imgW = cover.width() / cover.devicePixelRatio();
    const double imgH = cover.height() / cover.devicePixelRatio();

    // Compact layout (details-ref.jpg): one square rounded cover left of the header. The disc sits
    // behind it, so both rectangles come from compactLayout() and not from the wide Georgia metrics.
    if(m_theme->compactMode()) {
        const CompactLayout l = compactLayout();
        if(l.art.isEmpty()) {
            return;
        }
        m_artRect        = l.art.toRect();
        const double dpr = devicePixelRatioF();
        m_scaled         = cover.scaled(m_artRect.size() * dpr, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        m_scaled.setDevicePixelRatio(dpr);
        updateDiscArt();
        return;
    }

    const double edge = m_theme->scale(40);

    const double widthScale = ww * 0.75 / imgW;
    const double scale      = std::min(widthScale, maxH / imgH);
    const int w             = static_cast<int>(std::floor(imgW * scale));
    const int h             = static_cast<int>(std::floor(imgH * scale));

    const bool offCenter = scale == widthScale;
    const double centerX = offCenter ? std::round(ww * 0.66 - edge) : ww * 0.5;
    const int x          = static_cast<int>(std::round(centerX - 0.5 * w));
    int y{0};
    if(h < maxH - 1) {
        const int centreY = static_cast<int>(std::floor(maxH / 2 - h / 2.0));
        y = std::max(0, std::min(centreY, static_cast<int>(m_theme->scale(150) + 10 - m_theme->scale(40))));
    }
    m_artRect = {x, y, w, h};

    const double dpr = devicePixelRatioF();
    m_scaled         = cover.scaled(QSize{w, h} * dpr, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_scaled.setDevicePixelRatio(dpr);
    updateDiscArt();
}

// Details.findDiscArtPath: grCfg.discArtPathDefaults (cd/vinyl PNGs next to the track, or in Artwork/Scans)
QImage DetailsWidget::findDiscArtImage() const
{
    const Track& t = m_theme->track();
    if(!t.isValid()) {
        return {};
    }
    const int totalDiscs  = std::max(t.discTotal().toInt(), 0);
    const QString discNum = t.discNumber();
    QStringList patterns;
    if(totalDiscs > 1 && !discNum.isEmpty()) {
        patterns << u"*cd%1.png"_s.arg(discNum.toInt()) << u"*cd%1.png"_s.arg(discNum.toInt(), 2, 10, QChar{u'0'});
    }
    patterns << u"*cd.png"_s;
    if(const QString side = t.metaValue(u"VINYLSIDE"_s); !side.isEmpty()) {
        patterns << u"*vinyl%1.png"_s.arg(side);
    }
    patterns << u"*vinyl.png"_s;

    const QDir base{t.path()};
    for(const QString& sub : {QString{}, u"Artwork"_s, u"Scans"_s}) {
        const QDir dir = sub.isEmpty() ? base : QDir{base.filePath(sub)};
        if(!dir.exists()) {
            continue;
        }
        for(const QString& pattern : patterns) {
            const QFileInfoList matches = dir.entryInfoList({pattern}, QDir::Files, QDir::Name | QDir::IgnoreCase);
            if(!matches.isEmpty()) {
                QImage img{matches.front().absoluteFilePath()};
                if(!img.isNull()) {
                    return img;
                }
            }
        }
    }
    return {};
}

// Details.setDiscArtSize/Position (with artwork) + combineDiscArtWithCover/createDiscArtCoverMask + setDiscArtShadow
void DetailsWidget::updateDiscArt()
{
    m_staticValid = false;
    m_disc       = {};
    m_discShadow = {};
    m_discRect   = {};
    if(m_scaled.isNull()) {
        return;
    }

    const QString key = m_theme->track().path() + u"|"_s + m_theme->track().discNumber();
    bool fromFolder{false};
    if(key != m_discSourceKey) {
        m_discSourceKey = key;
        m_discSource    = findDiscArtImage();
    }
    fromFolder = !m_discSource.isNull();

    const double sizeCorr    = m_theme->scale(4);
    const double margin      = m_theme->scale(2);
    const double marginRight = m_theme->scale(36);
    const double amount      = 0.455; // grSet.discArtDisplayAmount

    // Compact layout: the disc is the same size as the square cover and sticks out to the right by
    // a third of its diameter (details-ref.jpg); it sits behind the cover, which is drawn on top.
    if(m_theme->compactMode()) {
        const CompactLayout l = compactLayout();
        if(l.disc.isEmpty()) {
            return;
        }
        m_discRect = l.disc.toRect();
    }
    else {
        const int discSize = static_cast<int>(m_artRect.height() - sizeCorr);
        if(discSize < 10) {
            return;
        }
        int discX = static_cast<int>(
            std::floor(m_artRect.x() + m_artRect.width() - discSize * (1 - amount) - marginRight));
        if(discX + discSize > width()) {
            discX = static_cast<int>(width() - discSize - marginRight);
        }
        m_discRect = {discX, static_cast<int>(m_artRect.y() + margin), discSize, discSize};
    }
    // Both branches above set m_discRect to a square, so its width is the disc diameter
    const int discSize = m_discRect.width();

    const double dpr = devicePixelRatioF();
    const int px     = static_cast<int>(std::round(discSize * dpr));
    QImage disc{px, px, QImage::Format_ARGB32_Premultiplied};
    disc.fill(Qt::transparent);
    {
        QPainter p{&disc};
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        if(fromFolder) {
            p.drawImage(QRect{0, 0, px, px}, m_discSource);
        }
        else {
            // 'cdAlbumCover' stub: the cover printed on a CD between rim and hub
            p.drawImage(QRect{0, 0, px, px}, QImage{u":/georgia/images/common-cd-transparent.png"_s});
            const double lineW     = m_theme->scale(25) * dpr;
            const double innerSize = px * 0.666 + lineW * 0.5;
            const double innerR    = px * 0.5 - innerSize * 0.5;
            QPainterPath ring;
            ring.addEllipse(QRectF{lineW * 0.5, lineW * 0.5, px - lineW, px - lineW});
            QPainterPath hub;
            hub.addEllipse(QPointF{px * 0.5, px * 0.5}, innerR, innerR);
            p.setClipPath(ring.subtracted(hub));
            p.drawPixmap(QRect{0, 0, px, px}, m_theme->cover());
        }
    }
    m_disc = QPixmap::fromImage(disc);
    m_disc.setDevicePixelRatio(dpr);

    // Shadow: outer ring + inner glow, blurred
    const double shadow = m_theme->scale(6);
    const QColor colour = m_theme->palette().g(u"discArtShadow"_s, QColor{0, 0, 0, 60});
    const int pad       = static_cast<int>(shadow * 3);
    QImage shadowImg{discSize + pad * 2, discSize + pad * 2, QImage::Format_ARGB32_Premultiplied};
    shadowImg.fill(Qt::transparent);
    {
        QPainter p{&shadowImg};
        p.setRenderHint(QPainter::Antialiasing);
        const double offset = shadow * 2;
        p.setPen(QPen{colour, offset});
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QRectF{pad + offset, pad + offset + margin, discSize - offset, discSize - offset});
    }
    m_discShadow   = QPixmap::fromImage(blurAlpha(shadowImg, static_cast<int>(shadow)));
    m_shadowOffset = QPoint{-pad, -pad};
}

// grCfg.metadataGridDefaults, evaluated against the fooyin track
std::vector<DetailsWidget::GridRow> DetailsWidget::gridRows() const
{
    const Track& t = m_theme->track();
    std::vector<GridRow> rows;
    const bool compact = m_theme->compactMode();
    // The compact grid uses the reference's labels; every other row keeps its existing label
    const auto add = [&rows, compact](const QString& label, const QString& value) {
        if(!value.trimmed().isEmpty()) {
            rows.push_back({compact ? compactLabel(label) : label, value});
        }
    };

    const QString discSubtitle = t.metaValue(u"DISCSUBTITLE"_s);
    if(!discSubtitle.isEmpty()) {
        add(u"Disc"_s, (t.discNumber().isEmpty() ? QString{} : u"Disc %1 – "_s.arg(t.discNumber())) + discSubtitle);
    }
    if(const QString type = t.metaValue(u"RELEASETYPE"_s); type.compare("album"_L1, Qt::CaseInsensitive) != 0) {
        add(u"Rel. Type"_s, type);
    }
    const QString date = t.date();
    if(date.size() == 4) {
        add(u"Year"_s, date);
    }
    else if(!date.isEmpty()) {
        // The compact card has a single "Year" line, so a full release date is reduced to its year;
        // the wide grid keeps the full date with the age in brackets
        if(compact) {
            add(u"Year"_s, date.left(4));
        }
        else {
            const QDate d     = QDate::fromString(date.left(10), Qt::ISODate);
            const QString age = ageString(d);
            add(u"Rel. Date"_s, date + (age.isEmpty() ? QString{} : u" ("_s + age + u")"_s));
        }
    }
    add(u"Edition"_s, t.metaValue(u"EDITION"_s));
    QString label = joinMeta(t, u"LABEL"_s);
    if(label.isEmpty()) {
        label = joinMeta(t, u"PUBLISHER"_s);
    }
    add(u"Label"_s, label);
    QString catalog = t.metaValue(u"CATALOGNUMBER"_s);
    if(catalog.isEmpty()) {
        catalog = t.metaValue(u"CATALOG"_s);
    }
    QString country = t.metaValue(u"RELEASECOUNTRY"_s);
    if(country == "AF"_L1) {
        country = u"XW"_s;
    }
    // showGridReleaseFlags 'logo': the flag replaces the country text. The compact grid never draws
    // logos, so there the country is always the text.
    const QString flag =
        !compact && country != "XW"_L1 && !country.isEmpty() ? GeorgiaTheme::countryFlagPath(country) : QString{};
    if(!catalog.isEmpty()) {
        add(u"Catalog"_s, catalog + (country.isEmpty() || !flag.isEmpty() ? QString{} : u" / "_s + country));
        if(!flag.isEmpty()) {
            rows.back().logo = flag;
        }
    }
    else if(!country.isEmpty() && country != "XW"_L1) {
        if(!flag.isEmpty()) {
            rows.push_back({u"Rel. Country"_s, QString{}, flag, true});
        }
        else {
            add(u"Rel. Country"_s, country);
        }
    }
    if(!t.trackNumber().isEmpty()) {
        QString track = QString::number(t.trackNumber().toInt());
        if(!t.trackTotal().isEmpty()) {
            // the reference shows "10 / 13", with spaces around the slash
            track += compact ? u" / "_s : u"/"_s;
            track += QString::number(t.trackTotal().toInt());
        }
        if(t.discTotal().toInt() > 1) {
            track += u"   CD %1/%2"_s.arg(t.discNumber()).arg(t.discTotal().toInt());
        }
        add(u"Track"_s, track);
    }
    add(u"Genre"_s, t.genres().join(MiddleDot));
    add(u"Style"_s, joinMeta(t, u"STYLE"_s));
    add(u"Release"_s, t.metaValue(u"RELEASE"_s));
    // showGridCodecLogo / showGridChannelLogo 'logo' (black logos on light details backgrounds).
    // The compact layout always sits on the dark backdrop, so there the white logos are used.
    const bool lightBg     = !compact && m_theme->palette().g(u"detailsText"_s).lightnessF() < 0.5;
    const QString bw       = lightBg ? u"black"_s : u"white"_s;
    const QString codecLogo = u":/georgia/images/codec/%1-%2.png"_s.arg(codecLogoName(t), bw);
    // the compact grid shows the codec and channel names as text, never as logos
    if(!compact && !codecLogoName(t).isEmpty() && QFile::exists(codecLogo)) {
        rows.push_back({u"Codec"_s, QString{}, codecLogo, true});
    }
    else {
        add(u"Codec"_s, t.codec());
    }
    const QString channelLogo = u":/georgia/images/channels/%1-%2.png"_s.arg(channelLogoName(t.channels()), bw);
    if(!compact && !channelLogoName(t.channels()).isEmpty() && QFile::exists(channelLogo)) {
        rows.push_back({u"Channels"_s, QString{}, channelLogo, true});
    }
    else switch(t.channels()) {
        case 0:
            break;
        case 1:
            add(u"Channels"_s, u"Mono"_s);
            break;
        case 2:
            add(u"Channels"_s, u"Stereo"_s);
            break;
        case 6:
            add(u"Channels"_s, u"5.1"_s);
            break;
        case 8:
            add(u"Channels"_s, u"7.1"_s);
            break;
        default:
            add(u"Channels"_s, u"%1 channels"_s.arg(t.channels()));
            break;
    }
    {
        QStringList source;
        if(!t.codecProfile().isEmpty()) {
            source << t.codecProfile();
        }
        if(t.encoding().compare("lossless"_L1, Qt::CaseInsensitive) == 0 && t.bitDepth() > 0) {
            source << u"%1 bit"_s.arg(t.bitDepth());
        }
        if(t.sampleRate() > 44100) {
            source << QString::number(t.sampleRate() / 1000.0) + u" kHz"_s;
        }
        if(const QString media = t.metaValue(u"MEDIA"_s); !media.isEmpty()) {
            source << media;
        }
        add(u"Source"_s, source.join(MiddleDot));
    }
    if(t.bitrate() > 0) {
        add(u"Data"_s, u"%1 kbps"_s.arg(t.bitrate()) + MiddleDot
                           + QString::number(static_cast<double>(t.fileSize()) / 1048576.0, 'f', 1) + u" MB"_s);
    }
    add(u"Added"_s, compact ? compactDate(t.addedTime()) : dateWithAge(t.addedTime()));
    add(u"Last Played"_s, compact ? compactDate(t.lastPlayed()) : dateWithAge(t.lastPlayed()));
    add(u"Play Count"_s, playCountTally(t.playCount()));
    if(const int stars = static_cast<int>(std::round(t.rating() * 5)); stars > 0) {
        add(u"Rating"_s, QString{u"★ "_s}.repeated(stars).trimmed());
    }
    add(u"Mood"_s, t.metaValue(u"MOOD"_s));
    add(u"Playing List"_s, m_theme->playingPlaylistName());

    // The compact card is limited to exactly five lines (Year, Track, Genre, Codec, Data), in that
    // order; the wide grid keeps every row above, in its original order.
    if(compact) {
        static const std::vector<QString> wanted{
            u"Year"_s, u"Track"_s, u"Genre"_s, u"Codec"_s, u"Data"_s};
        std::vector<GridRow> filtered;
        filtered.reserve(wanted.size());
        for(const QString& wantedLabel : wanted) {
            const auto it = std::find_if(rows.cbegin(), rows.cend(),
                                         [&wantedLabel](const GridRow& row) { return row.label == wantedLabel; });
            if(it != rows.cend()) {
                filtered.push_back(*it);
            }
        }
        return filtered;
    }
    return rows;
}

// drawGridTimeline: added -> first played -> last played -> now
void DetailsWidget::drawTimeline(QPainter& p, const QRectF& rect)
{
    const Track& t     = m_theme->track();
    const Palette& pal = m_theme->palette();
    const bool uhd     = m_theme->resolution() == GeorgiaTheme::Res::UHD;
    const double lineW = uhd ? 3 : 2;
    const double extra = m_theme->scale(3);
    const double drawW = std::floor(rect.width() - extra - 1 - lineW / 2);

    p.fillRect(QRectF{rect.x(), rect.y(), drawW + extra + lineW, rect.height()}, pal.g(u"timelineAdded"_s));

    const auto now   = static_cast<double>(QDateTime::currentMSecsSinceEpoch());
    double added     = static_cast<double>(t.addedTime());
    const auto first = static_cast<double>(t.firstPlayed());
    const auto last  = static_cast<double>(t.lastPlayed());
    if(first <= 0) {
        return;
    }
    if(added <= 0 || added > first) {
        added = first;
    }
    const double age = std::max(1.0, now - added);
    const double r1  = std::clamp((first - added) / age, 0.0, 1.0);
    const double r2  = std::clamp((std::max(last, first) - added) / age, 0.0, 1.0);
    const double x1  = std::floor(drawW * r1) + extra;
    const double x2  = std::floor(drawW * r2) + extra;
    p.fillRect(QRectF{rect.x() + x1, rect.y(), drawW - x1 + extra, rect.height()}, pal.g(u"timelinePlayed"_s));
    p.fillRect(QRectF{rect.x() + x2, rect.y(), drawW - x2 + extra + lineW, rect.height()}, pal.g(u"timelineUnplayed"_s));
    for(const double x : {x1, x2}) {
        p.fillRect(QRectF{rect.x() + x - lineW / 2, rect.y(), lineW, rect.height()}, QColor{255, 255, 255, 150});
    }
}

void DetailsWidget::invalidateStatic()
{
    m_staticValid = false;
    update();
}

void DetailsWidget::paintEvent(QPaintEvent* /*event*/)
{
    const double dpr = devicePixelRatioF();
    if(!m_staticValid || m_static.size() != size() * dpr) {
        m_static = QPixmap{size() * dpr};
        m_static.setDevicePixelRatio(dpr);
        QPainter sp{&m_static};
        renderStatic(sp);
        m_staticValid = true;
    }

    QPainter p{this};
    p.drawPixmap(0, 0, m_static);
    if(!m_theme->isPlaying() || m_scaled.isNull()) {
        return;
    }

    // drawDiscArt: disc behind the front cover (discArtOnTop off). In the compact layout the disc is
    // wider than the cover, so the cover must not be clipped by the wide layout's height test.
    const bool compact = m_theme->compactMode();
    if(!m_disc.isNull() && (compact || (m_discRect.y() >= m_artRect.y() && m_discRect.height() <= m_artRect.height()))) {
        if(m_discAngle != 0) {
            p.save();
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.translate(QRectF{m_discRect}.center());
            p.rotate(m_discAngle);
            p.drawPixmap(QPointF{-m_discRect.width() / 2.0, -m_discRect.height() / 2.0}, m_disc);
            p.restore();
        }
        else {
            p.drawPixmap(m_discRect.topLeft(), m_disc);
        }
    }
    if(compact) {
        // rounded square cover, like the artwork page (details-ref.jpg)
        const double radius = m_theme->scale(14);
        p.setRenderHint(QPainter::Antialiasing);

        // Soft shadow around the cover: a few rounded rectangles that grow outwards with decreasing
        // opacity and a small downward offset, so the cover separates from the blurred backdrop.
        // Drawn per frame (the cover is), after the disc, so the shadow also falls on the disc.
        const QRectF art{m_artRect};
        const double blur   = m_theme->scale(8);
        const double offset = m_theme->scale(3);
        constexpr int ShadowLayers = 6;
        constexpr double ShadowPeak = 40.0;
        p.setPen(Qt::NoPen);
        for(int i{ShadowLayers}; i >= 1; --i) {
            const double grow = blur * i / ShadowLayers;
            const int alpha   = static_cast<int>(std::round(ShadowPeak * (ShadowLayers - i + 1) / ShadowLayers));
            p.setBrush(QColor{0, 0, 0, alpha});
            p.drawRoundedRect(art.adjusted(-grow, -grow + offset, grow, grow + offset),
                              radius + grow, radius + grow);
        }

        QPainterPath clip;
        clip.addRoundedRect(art, radius, radius);
        p.save();
        p.setClipPath(clip);
        p.drawPixmap(m_artRect.topLeft(), m_scaled);
        p.restore();
        return;
    }
    p.drawPixmap(m_artRect.topLeft(), m_scaled);
}

// Vertical compact layout from details-ref.jpg: header (cover + disc, album, artist, accent bar) on
// top, "ALBUM INFORMATION" below it, then the metadata card. The header sits at a fixed vertical
// position (the page is centred against a full five-row card), and the card only grows downwards.
DetailsWidget::CompactLayout DetailsWidget::compactLayout() const
{
    CompactLayout l;
    const double w = width();
    const double h = height();
    if(w <= 0 || h <= 0) {
        return l;
    }

    // Margins: 10% of the width on each side, so the content is 80% of the window. This is a fraction
    // of the window, so it is not passed through scale() (which would double it on UHD).
    const double margin   = w * 0.1;
    const double contentW = w - margin * 2;

    const double accentH    = m_theme->scale(5);
    const double accentW    = m_theme->scale(92);
    const double accentGap  = m_theme->scale(18);
    const double headingGap = m_theme->scale(18);
    const double cardGap    = m_theme->scale(18);

    // Header: a square cover at ~33% of the window width, capped at 36% of the height. The disc is the
    // same size and sticks out to the right by a third of its diameter (details-ref.jpg).
    const double artSize  = std::min(w * 0.33, h * 0.36);
    const double discSize = artSize;
    const double discOut  = discSize / 3.0;

    // Text column: right of the disc, in the space that is left
    const double textLeft = margin + artSize + discOut + m_theme->scale(24);
    const double textW    = std::max(0.0, margin + contentW - textLeft);

    // Album: large upper case; a long title first shrinks the font, and only then gets elided
    const double albumBase = m_theme->hdQhd4k(38, 40, 42);
    const double albumMin  = m_theme->hdQhd4k(24, 26, 28);
    const QString album    = m_theme->track().album().toUpper();
    l.albumFont            = m_theme->helvetica(u"65 Medium"_s, albumBase);
    if(textW > 0) {
        for(double size = albumBase; size >= albumMin; size -= 1.0) {
            const QFont candidate = m_theme->helvetica(u"65 Medium"_s, size);
            l.albumFont           = candidate;
            if(album.isEmpty()) {
                break;
            }
            const QFontMetricsF fm{candidate};
            if(fm.boundingRect(QRectF{0, 0, textW, 10000}, Qt::TextWordWrap, album).height() <= fm.lineSpacing() * 2) {
                break;
            }
        }
    }
    l.artistFont  = m_theme->helvetica(u"45 Light"_s, m_theme->hdQhd4k(26, 28, 30));
    l.headingFont = m_theme->helvetica(u"55 Roman"_s, m_theme->hdQhd4k(16, 17, 18));
    l.headingFont.setLetterSpacing(QFont::AbsoluteSpacing, m_theme->scale(2));
    l.keyFont   = m_theme->helvetica(u"55 Roman"_s, m_theme->hdQhd4k(17, 18, 18));
    l.valueFont = m_theme->helvetica(u"45 Light"_s, m_theme->hdQhd4k(17, 18, 18) + 1);

    const QFontMetricsF albumFm{l.albumFont};
    const QFontMetricsF artistFm{l.artistFont};
    const QFontMetricsF headingFm{l.headingFont};

    const double headerH = std::max(artSize, albumFm.lineSpacing() * 2 + artistFm.height() + accentGap + accentH);

    const double headingH = headingFm.height();
    const double rowMin   = m_theme->scale(30);
    const double rowMax   = m_theme->scale(42);

    // The header keeps a fixed vertical position: the page is centred against a *full* card
    // (CardRowsMax rows at rowMax), never against the actual card. The number of rows only changes
    // cardH below, so the cover, the disc, the album, the artist and the accent bar never move when
    // rows appear or disappear.
    constexpr int CardRowsMax = 5; // gridRows() limits the compact card to five rows
    const double cardRefH  = CardRowsMax * rowMax;
    const double totalRefH = headerH + headingGap + headingH + cardGap + cardRefH;
    const double top       = std::max(0.0, (h - totalRefH) / 2.0);

    // The card holds as many of gridRows() as fit below the fixed header: rows are 42 high, shrunk
    // towards 30 when needed, and whatever still does not fit is dropped (the order is kept). The
    // card is sized to its content, so it only grows downwards and never pushes the header up.
    const int total   = static_cast<int>(gridRows().size());
    const double room = h - top - headerH - headingGap - headingH - cardGap - m_theme->scale(8);
    double rowHeight  = rowMax;
    if(total > 0 && room / total < rowMax) {
        rowHeight = std::max(rowMin, room / total);
    }
    int shown = total;
    if(total > 0) {
        shown = std::min(total, std::max(1, static_cast<int>(std::floor(room / rowHeight))));
    }
    const double cardH = shown > 0 ? shown * rowHeight : 0.0;

    // Header: cover on the left, disc behind it sticking out to the right
    l.art = QRectF{margin, top, artSize, artSize};
    l.disc = QRectF{margin + artSize - discSize + discOut, top, discSize, discSize};

    // Text column: right of the disc, in the space that is left
    const double textH   = albumFm.lineSpacing() * 2 + artistFm.height() + accentGap + accentH;
    const double textTop = top + std::max(0.0, (artSize - textH) / 2.0);
    l.album              = QRectF{textLeft, textTop, textW, albumFm.lineSpacing() * 2};
    l.artist             = QRectF{textLeft, l.album.bottom(), textW, artistFm.height()};
    l.accentBar          = QRectF{textLeft, l.artist.bottom() + accentGap, std::min(accentW, textW), accentH};

    l.heading = QRectF{margin, top + headerH + headingGap, contentW, headingH};
    l.card    = QRectF{margin, l.heading.bottom() + cardGap, contentW, cardH};

    l.rowHeight = rowHeight;
    l.rows      = shown;
    return l;
}

// The vertical compact Details page (details-ref.jpg). The cover and the disc are drawn per frame in
// paintEvent (the disc spins), so this only paints the backdrop, the texts and the metadata card.
void DetailsWidget::renderCompact(QPainter& p, const CompactLayout& l)
{
    if(l.art.isEmpty()) {
        return;
    }
    const Track& t = m_theme->track();

    // Disc shadow (static; the disc itself and the cover are drawn per frame in paintEvent)
    if(!m_disc.isNull() && !m_discShadow.isNull()) {
        p.drawPixmap(m_discRect.topLeft() + m_shadowOffset, m_discShadow);
    }

    // Album: upper case, light, up to two lines then elided
    const QString album = t.album();
    if(!album.isEmpty()) {
        const QFontMetricsF fm{l.albumFont};
        p.setFont(l.albumFont);
        p.setPen(Glass::text());
        p.drawText(l.album, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                   elideLines(fm, album.toUpper(), l.album.width(), 2));
    }

    // Artist: upper case, smaller and dimmed
    const QString artist = t.artists().isEmpty() ? t.effectiveAlbumArtist() : t.artists().join(u", "_s);
    if(!artist.isEmpty()) {
        const QFontMetricsF fm{l.artistFont};
        p.setFont(l.artistFont);
        p.setPen(Glass::secondaryText());
        p.drawText(l.artist, Qt::AlignLeft | Qt::AlignVCenter,
                   fm.elidedText(artist.toUpper(), Qt::ElideRight, l.artist.width()));
    }

    // Accent bar under the artist
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(m_theme->compactAccent());
    p.drawRoundedRect(l.accentBar, l.accentBar.height() / 2.0, l.accentBar.height() / 2.0);

    // Section heading
    p.setFont(l.headingFont);
    p.setPen(Glass::mutedText());
    p.drawText(l.heading, Qt::AlignLeft | Qt::AlignVCenter, u"ALBUM INFORMATION"_s);

    // Card: rounded, translucent fill with a hairline border
    if(l.card.height() > 0) {
        p.setBrush(QColor{255, 255, 255, 14});
        p.setPen(QPen{QColor{255, 255, 255, 30}, 1.0});
        p.drawRoundedRect(l.card, m_theme->scale(16), m_theme->scale(16));
    }

    // Rows: label on the left, value in a column starting at 42% of the card width
    const auto rows = gridRows();
    if(rows.empty() || l.rows <= 0) {
        return;
    }
    const QFontMetricsF keyFm{l.keyFont};
    const QFontMetricsF valueFm{l.valueFont};
    const double padX      = m_theme->scale(20);
    const double labelW    = l.card.width() * 0.42 - padX;
    const double valueLeft = l.card.x() + l.card.width() * 0.42;
    const double valueW    = l.card.right() - padX - valueLeft;
    if(labelW <= 0 || valueW <= 0) {
        return;
    }

    p.setRenderHint(QPainter::TextAntialiasing);
    const int shown = std::min(static_cast<int>(rows.size()), l.rows);
    for(int i{0}; i < shown; ++i) {
        const auto& row = rows[static_cast<size_t>(i)];
        const double y  = l.card.y() + i * l.rowHeight;
        const QRectF cell{l.card.x() + padX, y, l.card.width() - padX * 2, l.rowHeight};

        // The rating row is the only accented value
        const QColor valueColour = row.label == "Rating"_L1 ? m_theme->compactAccent() : Glass::text();
        p.setFont(l.keyFont);
        p.setPen(Glass::mutedText());
        p.drawText(QRectF{cell.x(), y, labelW, l.rowHeight}, Qt::AlignLeft | Qt::AlignVCenter,
                   keyFm.elidedText(row.label, Qt::ElideRight, labelW));
        if(!row.value.isEmpty()) {
            p.setFont(l.valueFont);
            p.setPen(valueColour);
            p.drawText(QRectF{valueLeft, y, valueW, l.rowHeight}, Qt::AlignLeft | Qt::AlignVCenter,
                       valueFm.elidedText(row.value, Qt::ElideRight, valueW));
        }

        // Separator between the rows, inset by 20 on both sides
        if(i + 1 < shown) {
            p.setPen(QPen{QColor{255, 255, 255, 25}, 1.0});
            const double lineY = std::round(y + l.rowHeight) + 0.5;
            p.drawLine(QPointF{l.card.x() + padX, lineY}, QPointF{l.card.right() - padX, lineY});
        }
    }
}

void DetailsWidget::renderStatic(QPainter& p)
{
    p.setRenderHint(QPainter::TextAntialiasing);
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    // Compact layout: the same blurred cover as Lyrics, no solid Georgia background.
    if(compact) {
        m_theme->backdrop()->paint(p, this);
        if(m_theme->isPlaying()) {
            renderCompact(p, compactLayout());
        }
        return;
    }
    p.fillRect(rect(), pal.g(u"bg"_s));

    if(!m_theme->isPlaying()) {
        return;
    }

    // * BACKGROUND * //
    if(m_scaled.isNull()) {
        if(!compact) {
            p.fillRect(rect(), pal.g(u"detailsBg"_s));
        }
    }
    else if(!compact) {
        p.fillRect(QRect{0, m_artRect.y(), m_artRect.x(), m_artRect.height()}, pal.g(u"detailsBg"_s));
        // disc shadow (static); the disc and cover are drawn per frame in paintEvent
        if(!m_disc.isNull() && !m_discShadow.isNull() && m_discRect.y() >= m_artRect.y()
           && m_discRect.height() <= m_artRect.height()) {
            p.drawPixmap(m_discRect.topLeft() + m_shadowOffset, m_discShadow);
        }
    }

    // * METADATA GRID * //
    const double edge       = m_theme->scale(40);
    const double artX       = m_scaled.isNull() ? width() * 0.5 : m_artRect.x();
    const double artBottom  = m_scaled.isNull() ? height() : m_artRect.bottom();
    const double contentW   = std::floor(artX - edge * 1.5);
    if(contentW <= 150) {
        return;
    }
    const double lineSpacing = m_theme->scale(30);
    double top               = (m_scaled.isNull() ? 0 : m_artRect.y()) + edge;
    const QColor text        = compact ? Glass::text() : pal.g(u"detailsText"_s);
    // the metadata grid keys sit next to the values: on the glass backdrop they are the muted tone
    const QColor keyText     = compact ? Glass::secondaryText() : text;

    // Album (showGridArtist/Title are off by default, so the album leads), up to two lines
    const QString album = m_theme->track().album();
    if(!album.isEmpty()) {
        const QFont albumFont = m_theme->helvetica(u"65 Medium"_s, m_theme->hdQhd4k(20, 22, 22));
        const QFontMetricsF fm{albumFont};
        QRectF bound = fm.boundingRect(QRectF{0, 0, contentW, 10000}, Qt::TextWordWrap, album);
        const double h = std::min(bound.height(), fm.lineSpacing() * 2);
        p.setFont(albumFont);
        p.setPen(text);
        p.save();
        p.setClipRect(QRectF{edge, top, contentW, h});
        p.drawText(QRectF{edge, top, contentW, h}, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, album);
        p.restore();
        top += h + std::floor(lineSpacing * 0.33);
    }

    // Timeline
    {
        const double timelineH = m_theme->scale(8);
        drawTimeline(p, QRectF{edge, top + std::floor(lineSpacing * 0.33), artX - edge * 2, timelineH});
        top += timelineH + lineSpacing;
    }

    // Columns
    const auto rows       = gridRows();
    const QFont keyFont   = m_theme->helvetica(u"55 Roman"_s, m_theme->hdQhd4k(17, 18, 18));
    const QFont valueFont = m_theme->helvetica(u"45 Light"_s, m_theme->hdQhd4k(17, 18, 18) + 1);
    const QFontMetricsF keyFm{keyFont};
    const QFontMetricsF valueFm{valueFont};
    double keyW{0};
    for(const auto& row : rows) {
        keyW = std::max(keyW, std::ceil(keyFm.horizontalAdvance(row.label) + keyFont.pixelSize() / 3.0) + 1);
    }
    const double columnMargin = m_theme->scale(10);
    const double valueLeft    = edge + keyW + columnMargin;
    const double valueW       = contentW - columnMargin - keyW + m_theme->scale(5);

    const double lineH = valueFm.height();
    for(const auto& row : rows) {
        QRectF bound = row.value.isEmpty()
                         ? QRectF{0, 0, 0, valueFm.lineSpacing()}
                         : valueFm.boundingRect(QRectF{0, 0, valueW, 10000}, Qt::TextWordWrap | Qt::AlignLeft, row.value);
        double cellH = bound.height() + 5;

        // drawGridImage: logo scaled to one text line, after the last line of the value (or on a new line)
        QImage logo;
        QRectF logoRect;
        if(!row.logo.isEmpty()) {
            logo                = QImage{row.logo};
            const double ratio  = lineH / std::max(1, logo.height());
            const double logoW  = std::round(logo.width() * ratio);
            const double logoH  = std::round(logo.height() * ratio);
            double lastLineW{0};
            if(!row.value.isEmpty()) {
                // width of the last wrapped line
                QTextLayout layout{row.value, valueFont};
                layout.beginLayout();
                QTextLine line;
                while((line = layout.createLine()).isValid()) {
                    line.setLineWidth(valueW);
                    lastLineW = line.naturalTextWidth();
                }
                layout.endLayout();
            }
            const double xOffset = row.logoOnly ? 0 : m_theme->scale(8);
            double x             = valueLeft + lastLineW + xOffset;
            double y             = top + (row.logoOnly ? -1 : bound.height() - lineH + 2);
            if(x + logoW > valueLeft + valueW) {
                x = valueLeft;
                y += lineH;
                cellH += lineH;
            }
            logoRect = {x, y, logoW, logoH};
        }

        if(top + bound.height() >= artBottom) {
            break;
        }
        QColor valueColour = text;
        if(row.label == "Rating"_L1) {
            valueColour = compact ? m_theme->compactAccent() : pal.g(u"detailsRating"_s);
        }
        p.setFont(keyFont);
        p.setPen(keyText);
        p.drawText(QRectF{edge, top, keyW, cellH}, Qt::AlignLeft | Qt::AlignTop,
                   keyFm.elidedText(row.label, Qt::ElideRight, keyW));
        if(!row.value.isEmpty()) {
            p.setFont(valueFont);
            p.setPen(valueColour);
            p.drawText(QRectF{valueLeft, top, valueW, cellH}, Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, row.value);
        }
        if(!logo.isNull()) {
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.drawImage(logoRect, logo);
        }
        top += cellH + 5;
    }
}
} // namespace Fooyin::Georgia
