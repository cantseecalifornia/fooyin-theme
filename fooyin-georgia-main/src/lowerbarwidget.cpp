#include "lowerbarwidget.h"

#include "georgiatheme.h"

#include <core/coresettings.h>
#include <core/player/playercontroller.h>
#include <core/track.h>
#include <utils/settings/settingsmanager.h>

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QTimerEvent>

using namespace Qt::StringLiterals;

namespace {
// Reborn-Symbols code points (gr-common.js RebornSymbols)
// U+FE0E forces text presentation; otherwise Qt renders these code points with a colour emoji font.
const QString SymPlay{u"\u25B6\uFE0E"_s};
const QString SymPause{u"\u23F8\uFE0E"_s};
const QString SymStop{u"\u23F9\uFE0E"_s};
const QString SymNext{u"\u23E9\uFE0E"_s};
const QString SymPrev{u"\u23EA\uFE0E"_s};
const QString SymPlaybackDefault{QChar{0xF2F0}};
const QString SymRepeatPlaylist{QChar{0xF2F9}};
const QString SymRepeatTrack{QChar{0xF2F1}};
const QString SymShuffle{QChar{0xF074}};
const QString SymVolume{QChar{0xF026}};

constexpr int HoverInStep  = 40;
constexpr int HoverOutStep = 15;
constexpr int DownInStep   = 100;
constexpr int DownOutStep  = 50;
constexpr int TimerDelay   = 25;

// gr-helpers.js FormatPlaybackLength / %playback_time%
QString formatTime(uint64_t ms)
{
    const uint64_t total = (ms + 500) / 1000;
    const uint64_t h     = total / 3600;
    const uint64_t m     = (total % 3600) / 60;
    const uint64_t s     = total % 60;
    if(h > 0) {
        return u"%1:%2:%3"_s.arg(h).arg(m, 2, 10, QChar{u'0'}).arg(s, 2, 10, QChar{u'0'});
    }
    return u"%1:%2"_s.arg(m).arg(s, 2, 10, QChar{u'0'});
}

QString formatTimeFloor(uint64_t ms)
{
    const uint64_t total = ms / 1000;
    const uint64_t h     = total / 3600;
    const uint64_t m     = (total % 3600) / 60;
    const uint64_t s     = total % 60;
    if(h > 0) {
        return u"%1:%2:%3"_s.arg(h).arg(m, 2, 10, QChar{u'0'}).arg(s, 2, 10, QChar{u'0'});
    }
    return u"%1:%2"_s.arg(m).arg(s, 2, 10, QChar{u'0'});
}

// GDI+ DrawString adds 1/6 em padding on each side of the layout box.
double gdipPad(const QFont& font)
{
    return font.pixelSize() / 6.0;
}

// grTF.artist: $if3($meta(artist),%composer%,%performer%,%album artist%)
QString trackArtist(const Fooyin::Track& t)
{
    if(!t.artists().isEmpty()) {
        return t.artists().join(u", "_s);
    }
    if(!t.composer().isEmpty()) {
        return t.composer();
    }
    if(!t.performer().isEmpty()) {
        return t.performer();
    }
    return t.albumArtists().join(u", "_s);
}

// grTF.title + original_artist
QString trackTitle(const Fooyin::Track& t)
{
    QString title = t.effectiveTitle();
    const QString translation = t.metaValue(u"TRANSLATION"_s);
    if(!translation.isEmpty()) {
        title += u" ["_s + translation + u"]"_s;
    }
    return title + u" "_s; // Georgia appends the (empty) original artist with a space
}

// grTF.tracknum: [%tracknumber%.]
[[maybe_unused]] QString trackNumber(const Fooyin::Track& t)
{
    QString n = t.trackNumber();
    if(bool ok{false}; n.toInt(&ok) >= 0 && ok && n.size() < 2) {
        n = n.rightJustified(2, u'0'); // foobar2000 pads %tracknumber%
    }
    return n.isEmpty() ? QString{} : n + u"."_s;
}

// grTF.disc
QString trackDisc(const Fooyin::Track& t)
{
    bool ok{false};
    const int total = t.discTotal().toInt(&ok);
    if(!ok || total <= 1) {
        return {};
    }
    return u"CD %1/%2"_s.arg(t.discNumber(), t.discTotal());
}
} // namespace

namespace Fooyin::Georgia {
LowerBarWidget::LowerBarWidget(GeorgiaTheme* theme, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    updateFixedHeight();

    auto* player = m_theme->player();
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(player, &PlayerController::playStateChanged, this, [this]() {
        if(m_theme->player()->playState() == Player::PlayState::Stopped) {
            m_position = 0;
        }
        update();
    });
    QObject::connect(player, &PlayerController::playModeChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(player, &PlayerController::positionChanged, this, [this](uint64_t ms) {
        m_position = ms;
        if(!m_seeking) {
            update();
        }
    });
    m_theme->settings()->subscribe<Settings::Core::OutputVolume>(this, [this]() { update(); });

    m_position = player->currentPosition();

    m_volumeAnim = new QVariantAnimation(this);
    m_volumeAnim->setDuration(250);
    m_volumeAnim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_volumeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_volumeReveal = value.toDouble();
        update();
    });
#ifdef GEORGIA_DEV_HOOKS // headless test hooks (cmake -DGEORGIA_DEV_HOOKS=ON)
    if(qEnvironmentVariableIsSet("GEORGIA_SNAPSHOT_VOLUME")) { // development aid for headless checks
        QTimer::singleShot(500, this, [this]() { triggerButton(Btn::Volume); });
    }
#endif
}

QString LowerBarWidget::name() const
{
    return u"Georgia Lower Bar"_s;
}

QString LowerBarWidget::layoutName() const
{
    return u"GeorgiaLowerBar"_s;
}

QSize LowerBarWidget::sizeHint() const
{
    return {800, m_theme->scaleI(120)};
}

QSize LowerBarWidget::minimumSizeHint() const
{
    return {300, m_theme->scaleI(120)};
}

void LowerBarWidget::changeEvent(QEvent* event)
{
    FyWidget::changeEvent(event);
    if(event->type() == QEvent::ScreenChangeInternal) {
        updateFixedHeight();
    }
}

void LowerBarWidget::updateFixedHeight()
{
    setFixedHeight(m_theme->scaleI(120));
}

LowerBarWidget::Metrics LowerBarWidget::metrics() const
{
    Metrics m;
    const double ww    = width();
    const double wh    = height();
    m.edgeMargin       = m_theme->scale(40);
    m.lowerBarHeight   = wh;
    m.textMargin       = m_theme->scale(15);
    m.seekbarX         = m.edgeMargin;
    m.seekbarW         = ww - m.edgeMargin * 2;
    m.seekbarH         = m_theme->scale(12);
    m.seekbarY         = std::round(wh - m.edgeMargin);
    m.btnSize          = m_theme->scale(32);
    m.btnSpacing       = m_theme->scale(5);
    // getLowerBarButtonsY (default layout)
    m.btnY = std::round((m.lowerBarHeight - m.btnSize) * 0.5 - m.textMargin * 0.66);

    // VolumeButton.setMetrics
    const double volX   = (ww - (m.btnSize * static_cast<int>(Btn::Count) + m.btnSpacing * (static_cast<int>(Btn::Count) - 1))) * 0.5
                      + (m.btnSize + m.btnSpacing) * static_cast<int>(Btn::Volume);
    const double center = std::floor(m.btnSize / 2 + m_theme->scale(4));
    const double volW   = ww < m_theme->scale(600) ? std::min(std::round(ww - m.edgeMargin - (volX + 32 * m_theme->scale(1.25))),
                                                              m_theme->scale(100))
                                                   : m_theme->scale(100);
    const double volH   = m_theme->scale(12);
    m.volumeBar         = {volX + 32 * m_theme->scale(1.25), m.btnY + (center - volH), volW, volH};
    return m;
}

void LowerBarWidget::layoutButtons()
{
    const Metrics m       = metrics();
    const double total    = m.btnSize * static_cast<int>(Btn::Count) + m.btnSpacing * (static_cast<int>(Btn::Count) - 1);
    const double x        = (width() - total) * 0.5;
    for(int i{0}; i < Btn::Count; ++i) {
        m_buttons[i].rect = {x + (m.btnSize + m.btnSpacing) * i, m.btnY, m.btnSize, m.btnSize};
    }
}

QString LowerBarWidget::timeText() const
{
    if(m_showRemaining) {
        const uint64_t duration = m_theme->track().duration();
        return u" -%1 "_s.arg(formatTime(duration > m_position ? duration - m_position : 0));
    }
    return u" %1 "_s.arg(formatTimeFloor(m_seeking ? m_seekPreview : m_position));
}

void LowerBarWidget::paintEvent(QPaintEvent* /*event*/)
{
    layoutButtons();

    QPainter p{this};
    p.setRenderHint(QPainter::TextAntialiasing);

    const Palette& pal = m_theme->palette();
    const Metrics m    = metrics();
    const double ww    = width();
    const bool playing = m_theme->isPlaying();
    const Track& track = m_theme->track();

    p.fillRect(rect(), pal.g(u"bg"_s));

    // * PANEL BOTTOM SHADOW (drawn by Georgia just above the lower bar) * //
    {
        const QColor shadow = pal.g(u"shadow"_s, QColor{0, 0, 0, 40});
        QColor transparent  = shadow;
        transparent.setAlpha(0);
        const double h = m_theme->scale(5) - 1;
        QLinearGradient grad{0, 0, 0, h};
        grad.setColorAt(0, shadow);
        grad.setColorAt(1, transparent);
        p.fillRect(QRectF{0, 0, ww, h}, grad);
    }

    const double fontSize = m_theme->hdQhd4k(18, 20, 20);
    const QFont artistFont = m_theme->helvetica(u"65 Medium"_s, fontSize);
    const QFont titleFont  = m_theme->helvetica(u"45 Light"_s, fontSize);
    const QFont timeFont   = m_theme->helvetica(u"65 Medium"_s, fontSize);
    const QFont lengthFont = m_theme->helvetica(u"45 Light"_s, fontSize);
    const QFont discFont   = m_theme->helvetica(u"45 Light"_s, fontSize);
    const QFontMetricsF artistFm{artistFont};
    const QFontMetricsF titleFm{titleFont};
    const QFontMetricsF timeFm{timeFont};
    const QFontMetricsF lengthFm{lengthFont};
    const QFontMetricsF discFm{discFont};

    const QString artist   = playing ? trackArtist(track) : QString{};
    const QString title    = playing ? trackTitle(track) : QString{};
    const QString tracknum = QString{}; // the track number is not shown in the lower bar
    const QString disc     = playing ? trackDisc(track) : QString{};
    const uint64_t length  = track.duration();
    const QString lengthStr = playing ? formatTime(length) : QString{};
    const QString time      = playing ? timeText() : QString{};

    // * setLowerBarMainMetrics * //
    const double totalBtnW = m.btnSize * static_cast<int>(Btn::Count) + m.btnSpacing * (static_cast<int>(Btn::Count) - 1);
    const double timeAreaW = ww > 400 ? (!disc.isEmpty() ? titleFm.horizontalAdvance(u"%1   %2   %3"_s.arg(disc, time, lengthStr))
                                                         : titleFm.horizontalAdvance(u" %1   %2"_s.arg(time, lengthStr)))
                                      : 0;
    const double availableW = std::round(ww * 0.5 - totalBtnW * 0.5 - m.edgeMargin * 2);

    // * setLowerBarTextMetrics * //
    const bool hasLength     = playing && length > 0;
    const bool noTrackNumber = true;
    const QString trackNumDisplay;
    // artist country flags (showLowerBarArtistFlags): %artistcountry%, up to 6
    std::vector<QImage> flags;
    if(playing) {
        for(const QString& country : track.metaValues(u"ARTISTCOUNTRY"_s)) {
            if(const QString path = GeorgiaTheme::countryFlagPath(country); !path.isEmpty() && flags.size() < 6) {
                flags.emplace_back(path);
            }
        }
    }
    const double flagW = flags.empty() ? 0 : m_theme->scale((14 + fontSize) * static_cast<double>(flags.size()));
    const double artistW  = flagW + artistFm.horizontalAdvance(u"   "_s + artist) + 2 * gdipPad(artistFont);
    const double artistH  = artistFm.height();
    const double trackNumW = titleFm.horizontalAdvance(trackNumDisplay);
    const double titleH   = titleFm.height();
    const bool oneLine    = false; // always two lines: artist above, title below
    const bool twoLines   = true;

    const double textStartY = std::round((m.lowerBarHeight - (titleH + m.textMargin)) / 2);
    const double artistX    = m.seekbarX + flagW;
    const double artistY    = textStartY - (twoLines ? std::ceil(artistH * 1.1) : 0);
    const double trackNumX  = oneLine ? std::floor(m.seekbarX + artistW) : m.seekbarX;
    const double titleX     = oneLine ? std::round(m.seekbarX + artistW + trackNumW)
                                      : (noTrackNumber ? m.seekbarX : std::round(m.seekbarX + trackNumW));

    const auto drawText = [&p](const QString& text, const QFont& font, const QColor& colour, const QRectF& box,
                               Qt::Alignment align, bool elide) {
        if(text.isEmpty()) {
            return;
        }
        p.setFont(font);
        p.setPen(colour);
        const double pad = gdipPad(font);
        QRectF inner     = box.adjusted(pad, 0, -pad, 0);
        QString str      = text;
        if(elide && inner.width() > 0) {
            str = QFontMetricsF{font}.elidedText(text, Qt::ElideRight, inner.width());
        }
        if(inner.width() <= 0) {
            inner.setWidth(QFontMetricsF{font}.horizontalAdvance(str) + 1);
        }
        p.drawText(inner, static_cast<int>(align | Qt::AlignTop | Qt::TextDontClip), str);
    };

    // * Artist, tracknum, title * //
    if(playing) {
        drawText(artist, artistFont, pal.g(u"lowerBarArtist"_s), QRectF{artistX, artistY, availableW - flagW, artistH},
                 Qt::AlignLeft, true);
        // MainUI.drawArtistCountryFlag('lowerBar')
        if(!flags.empty()) {
            p.save();
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            const double h    = artistH + m_theme->scale(2);
            const double w    = h * flags.front().width() / std::max(1, flags.front().height());
            double fx         = m.edgeMargin;
            const double fy   = std::round(artistY);
            for(const QImage& flag : flags) {
                p.drawImage(QRectF{fx, fy, w, h}, flag);
                fx += m_theme->scale(14 + fontSize);
            }
            p.restore();
        }
        // MainUI.getFormattedString('lowerBarTrackNum')
        const QString trackNumStr = oneLine && !hasLength && tracknum.isEmpty() ? u"–"_s : tracknum;
        drawText(trackNumStr, titleFont, pal.g(u"lowerBarTitle"_s), QRectF{trackNumX, textStartY, 0, titleH},
                 Qt::AlignLeft, false);
        drawText(title, titleFont, pal.g(u"lowerBarTitle"_s),
                 QRectF{titleX, textStartY, availableW - trackNumW, titleH}, Qt::AlignLeft, true);

        // * Playback time, length, disc number * //
        const double lengthW = lengthFm.horizontalAdvance(u"  "_s + lengthStr);
        const double lengthX = ww - m.edgeMargin - lengthW;
        const double timeW   = timeFm.horizontalAdvance(u"  "_s + time);
        const double timeX   = ww - m.edgeMargin - (hasLength ? timeW + lengthW : timeW);
        const double discW   = discFm.horizontalAdvance(u"  "_s + disc);
        const double discX   = timeX - discW;

        if(hasLength) {
            drawText(disc, discFont, pal.g(u"lowerBarTitle"_s), QRectF{discX, textStartY, discW, titleH},
                     Qt::AlignRight, false);
            drawText(time, timeFont, pal.g(u"lowerBarTime"_s), QRectF{timeX, textStartY, timeW, titleH},
                     Qt::AlignRight, false);
            drawText(lengthStr, lengthFont, pal.g(u"lowerBarLength"_s),
                     QRectF{lengthX, textStartY, lengthW, titleH}, Qt::AlignRight, false);
        }
        else {
            drawText(time, timeFont, pal.g(u"lowerBarTime"_s), QRectF{timeX, textStartY, timeW, titleH},
                     Qt::AlignRight, false);
        }
    }

    // * PROGRESS BAR (styleProgressBarDesign 'default') * //
    {
        const QRectF bar{m.seekbarX, m.seekbarY, m.seekbarW, m.seekbarH};
        p.fillRect(bar, pal.g(u"progressBar"_s));
        if(playing && length > 0) {
            const uint64_t pos      = m_seeking ? m_seekPreview : m_position;
            const double ratio      = std::clamp(static_cast<double>(pos) / static_cast<double>(length), 0.0, 1.0);
            const double progressW  = std::floor(m.seekbarW * ratio);
            p.fillRect(QRectF{m.seekbarX, m.seekbarY, progressW, m.seekbarH}, pal.g(u"progressBarFill"_s));
        }
    }

    // * TRANSPORT BUTTONS * //
    const auto state = m_theme->player()->playState();
    const auto mode  = m_theme->player()->playMode();
    QString orderIcon = SymPlaybackDefault;
    if(mode & Playlist::ShuffleTracks || mode & Playlist::ShuffleAlbums || mode & Playlist::Random) {
        orderIcon = SymShuffle;
    }
    else if(mode & Playlist::RepeatTrack) {
        orderIcon = SymRepeatTrack;
    }
    else if(mode & Playlist::RepeatPlaylist || mode & Playlist::RepeatAlbum) {
        orderIcon = SymRepeatPlaylist;
    }

    p.setRenderHint(QPainter::Antialiasing);
    drawButton(p, Btn::Stop, SymStop);
    drawButton(p, Btn::Prev, SymPrev);
    drawButton(p, Btn::PlayPause, state == Player::PlayState::Playing ? SymPause : SymPlay);
    drawButton(p, Btn::Next, SymNext);
    drawButton(p, Btn::PlaybackOrder, orderIcon);
    drawButton(p, Btn::Volume, SymVolume);

    // * VOLUME BAR (VolumeButton.draw, default design) * //
    if(m_volumeReveal > 0) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, false);
        const QRectF& v = m.volumeBar;
        // slides out from the volume button to the right
        p.setClipRect(QRectF{v.x() - 6, 0, (v.width() + 12) * m_volumeReveal, static_cast<double>(height())});
        p.setOpacity(m_volumeReveal);
        const double volume   = std::clamp(m_theme->settings()->value<Settings::Core::OutputVolume>(), 0.0, 1.0);
        const double fillW    = std::ceil(v.width() * volume);
        const bool uhd        = m_theme->resolution() == GeorgiaTheme::Res::UHD;
        const double pTop     = uhd ? 3 : 2;
        p.fillRect(QRectF{v.x() - m_theme->scale(2), v.y() + pTop, v.width() + m_theme->scale(2), v.height()},
                   pal.g(u"volumeBar"_s));
        p.setPen(QPen{pal.g(u"volumeBarFrame"_s), 1});
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRectF{v.x() - (uhd ? 5 : 2), v.y() + m_theme->scale(1), v.width() + (uhd ? 5 : 3), v.height() + 1});
        p.fillRect(QRectF{v.x(), v.y() + (uhd ? 7 : 4), std::max(0.0, fillW - m_theme->scale(2)),
                          v.height() - m_theme->scale(4)},
                   pal.g(u"volumeBarFill"_s));
        p.restore();
    }
}

// Buttons._drawTransportButton (styleTransportButtons 'default') composited like
// drawTopMenuBar: Default image, then Hovered/Down images with their animated alpha.
void LowerBarWidget::drawButton(QPainter& p, int index, const QString& icon)
{
    const Button& btn  = m_buttons[index];
    const Palette& pal = m_theme->palette();
    const double w     = btn.rect.width();
    const double h     = btn.rect.height();
    const double lineW = m_theme->scale(2);
    const double half  = m_theme->scale(1);
    const QFont font   = m_theme->symbols(std::round(32 * 0.5));

    const auto drawLayer = [&](const QColor& ellipse, const QColor& iconColour, double opacity) {
        if(opacity <= 0) {
            return;
        }
        p.save();
        p.setOpacity(opacity);
        p.translate(btn.rect.topLeft());
        const QRectF circle{half, half, w - lineW - 2, h - lineW - 1};
        p.setPen(QPen{ellipse, lineW});
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(circle);
        p.setPen(Qt::NoPen);
        p.setBrush(pal.g(u"transportEllipseBg"_s));
        p.drawEllipse(circle);
        p.setFont(font);
        p.setPen(iconColour);
        // Centre the glyph's ink box on the circle: AlignCenter uses the font metrics, which are
        // off for this icon font. Triangles (play) are nudged right for optical balance.
        const QRectF ink = QFontMetricsF{font}.tightBoundingRect(icon);
        const double nudge = icon == SymPlay ? ink.width() * 0.08 : 0.0;
        const QPointF origin{circle.center().x() - ink.width() / 2 - ink.left() + nudge,
                             circle.center().y() - ink.height() / 2 - ink.top()};
        p.drawText(origin, icon);
        p.restore();
    };

    drawLayer(pal.g(u"transportEllipseNormal"_s), pal.g(u"transportIconNormal"_s), 1.0);
    drawLayer(pal.g(u"transportEllipseHovered"_s), pal.g(u"transportIconHovered"_s), btn.hoverAlpha / 255.0);
    drawLayer(pal.g(u"transportEllipseDown"_s), pal.g(u"transportIconDown"_s), btn.downAlpha / 255.0);
}

void LowerBarWidget::setButtonState(int index, int state)
{
    for(int i{0}; i < Btn::Count; ++i) {
        const int newState = i == index ? state : 0;
        if(m_buttons[i].state != newState) {
            m_buttons[i].state = newState;
            if(!m_alphaTimer.isActive()) {
                m_alphaTimer.start(TimerDelay, this);
            }
        }
    }
}

void LowerBarWidget::timerEvent(QTimerEvent* event)
{
    if(event->timerId() != m_alphaTimer.timerId()) {
        FyWidget::timerEvent(event);
        return;
    }
    bool active{false};
    for(auto& btn : m_buttons) {
        switch(btn.state) {
            case 0:
                btn.hoverAlpha = std::max(0, btn.hoverAlpha - HoverOutStep);
                btn.downAlpha  = std::max(0, btn.downAlpha - DownOutStep);
                break;
            case 1:
                btn.hoverAlpha = std::min(255, btn.hoverAlpha + HoverInStep);
                btn.downAlpha  = std::max(0, btn.downAlpha - DownOutStep);
                break;
            case 2:
                btn.downAlpha  = std::min(255, btn.downAlpha + DownInStep);
                btn.hoverAlpha = std::max(0, btn.hoverAlpha - DownInStep);
                break;
            default:
                break;
        }
        const bool settled = (btn.state == 0 && btn.hoverAlpha == 0 && btn.downAlpha == 0)
                          || (btn.state == 1 && btn.hoverAlpha == 255 && btn.downAlpha == 0)
                          || (btn.state == 2 && btn.downAlpha == 255);
        active = active || !settled;
    }
    if(!active) {
        m_alphaTimer.stop();
    }
    update();
}

int LowerBarWidget::buttonAt(const QPointF& pos) const
{
    for(int i{0}; i < Btn::Count; ++i) {
        if(m_buttons[i].rect.contains(pos)) {
            return i;
        }
    }
    return -1;
}

bool LowerBarWidget::inSeekbar(const QPointF& pos) const
{
    const Metrics m = metrics();
    // Georgia's ProgressBar.mouseInThis is generous vertically
    const QRectF area{m.seekbarX, m.seekbarY - m_theme->scale(4), m.seekbarW, m.seekbarH + m_theme->scale(8)};
    return area.contains(pos);
}

bool LowerBarWidget::inVolumeBar(const QPointF& pos) const
{
    const Metrics m = metrics();
    return m.volumeBar.adjusted(-m.volumeBar.width() * 0.5, -m_theme->scale(6), m.volumeBar.width() * 0.5,
                                m_theme->scale(6))
        .contains(pos);
}

void LowerBarWidget::seekTo(double x)
{
    const Metrics m      = metrics();
    const uint64_t len   = m_theme->track().duration();
    const double ratio   = std::clamp((x - m.seekbarX) / m.seekbarW, 0.0, 1.0);
    m_seekPreview        = static_cast<uint64_t>(ratio * static_cast<double>(len));
    update();
}

void LowerBarWidget::setVolumeFromX(double x)
{
    const Metrics m = metrics();
    const double v  = std::clamp((x - m.volumeBar.x()) / m.volumeBar.width(), 0.0, 1.0);
    m_theme->settings()->set<Settings::Core::OutputVolume>(v);
}

void LowerBarWidget::triggerButton(int index)
{
    auto* player = m_theme->player();
    switch(index) {
        case Btn::Stop:
            player->stop();
            break;
        case Btn::Prev:
            player->previous();
            break;
        case Btn::PlayPause:
            player->playPause();
            break;
        case Btn::Next:
            player->next();
            break;
        case Btn::PlaybackOrder: {
            // Default -> Repeat playlist -> Repeat track -> Shuffle -> Default
            const auto mode = player->playMode();
            Playlist::PlayModes next{Playlist::Default};
            if(mode & (Playlist::ShuffleTracks | Playlist::ShuffleAlbums | Playlist::Random)) {
                next = Playlist::Default;
            }
            else if(mode & Playlist::RepeatTrack) {
                next = Playlist::ShuffleTracks;
            }
            else if(mode & (Playlist::RepeatPlaylist | Playlist::RepeatAlbum)) {
                next = Playlist::RepeatTrack;
            }
            else {
                next = Playlist::RepeatPlaylist;
            }
            player->setPlayMode(next);
            break;
        }
        case Btn::Volume:
            m_showVolumeBar = !m_showVolumeBar;
            m_volumeAnim->stop();
            m_volumeAnim->setStartValue(m_volumeReveal);
            m_volumeAnim->setEndValue(m_showVolumeBar ? 1.0 : 0.0);
            m_volumeAnim->start();
            break;
        default:
            break;
    }
}

void LowerBarWidget::mouseMoveEvent(QMouseEvent* event)
{
    const QPointF pos = event->position();
    if(m_seeking) {
        seekTo(pos.x());
        return;
    }
    if(m_volumeDrag) {
        setVolumeFromX(pos.x());
        return;
    }

    const int hovered = buttonAt(pos);
    if(m_pressedButton < 0) {
        setButtonState(hovered, hovered >= 0 ? 1 : 0);
    }

    const bool clickable = hovered >= 0 || inSeekbar(pos) || (m_showVolumeBar && inVolumeBar(pos));
    setCursor(clickable ? Qt::PointingHandCursor : Qt::ArrowCursor);
    FyWidget::mouseMoveEvent(event);
}

void LowerBarWidget::mousePressEvent(QMouseEvent* event)
{
    if(event->button() != Qt::LeftButton) {
        FyWidget::mousePressEvent(event);
        return;
    }
    const QPointF pos = event->position();
    const int btn     = buttonAt(pos);
    if(btn >= 0) {
        m_pressedButton = btn;
        setButtonState(btn, 2);
        return;
    }
    if(m_showVolumeBar && inVolumeBar(pos)) {
        m_volumeDrag = true;
        setVolumeFromX(pos.x());
        return;
    }
    if(inSeekbar(pos) && m_theme->isPlaying() && m_theme->player()->currentTrackSeekable()) {
        m_seeking = true;
        seekTo(pos.x());
        return;
    }

    // Time area toggles elapsed/remaining (Georgia 'PlaybackTime' button)
    const Metrics m = metrics();
    if(pos.x() > width() * 0.75 && pos.y() < m.seekbarY) {
        m_showRemaining = !m_showRemaining;
        update();
        return;
    }
    FyWidget::mousePressEvent(event);
}

void LowerBarWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if(event->button() != Qt::LeftButton) {
        FyWidget::mouseReleaseEvent(event);
        return;
    }
    const QPointF pos = event->position();
    if(m_seeking) {
        m_seeking = false;
        seekTo(pos.x());
        m_theme->player()->seek(m_seekPreview);
        m_position = m_seekPreview;
        update();
        return;
    }
    if(m_volumeDrag) {
        m_volumeDrag = false;
        update();
        return;
    }
    if(m_pressedButton >= 0) {
        const int pressed = m_pressedButton;
        m_pressedButton   = -1;
        const int over    = buttonAt(pos);
        setButtonState(over, over >= 0 ? 1 : 0);
        if(over == pressed) {
            triggerButton(pressed);
        }
        return;
    }
    FyWidget::mouseReleaseEvent(event);
}

void LowerBarWidget::wheelEvent(QWheelEvent* event)
{
    const QPointF pos = event->position();
    const int steps   = event->angleDelta().y() / 120;
    if(steps == 0) {
        return;
    }
    if(buttonAt(pos) == Btn::Volume || (m_showVolumeBar && inVolumeBar(pos))) {
        const double v = m_theme->settings()->value<Settings::Core::OutputVolume>();
        m_theme->settings()->set<Settings::Core::OutputVolume>(std::clamp(v + steps * 0.02, 0.0, 1.0));
        return;
    }
    if(inSeekbar(pos) && m_theme->isPlaying()) {
        const int64_t target = static_cast<int64_t>(m_position) + steps * 5000;
        m_theme->player()->seek(static_cast<uint64_t>(std::max<int64_t>(0, target)));
        return;
    }
    FyWidget::wheelEvent(event);
}

void LowerBarWidget::leaveEvent(QEvent* event)
{
    if(m_pressedButton < 0) {
        setButtonState(-1, 0);
    }
    FyWidget::leaveEvent(event);
}
} // namespace Fooyin::Georgia
