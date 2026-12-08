#include "lowerbarwidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"

#include <core/coresettings.h>
#include <core/player/playercontroller.h>
#include <core/track.h>
#include <utils/settings/settingsmanager.h>

#include <QColor>
#include <QEasingCurve>
#include <QFont>
#include <QFontMetricsF>
#include <QImage>
#include <QJsonObject>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QTimer>
#include <QTimerEvent>
#include <QVariant>

#include <algorithm>
#include <cmath>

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
// The compact volume glyph is a mute toggle, but Reborn-Symbols has no mute code point (U+F027,
// VolumeDown, is not in the font: checked against its cmap), so the muted state is shown by the
// colour of the same speaker glyph (see drawCompactButton) rather than by a glyph borrowed from
// another font.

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

// white (or near white) accents cannot get lighter: dim them instead
QColor accentHover(const QColor& c, bool pressed)
{
    if(c.lightnessF() > 0.9) {
        return c.darker(pressed ? 140 : 118);
    }
    return c.lighter(pressed ? 130 : 115);
}

// 6е: a fade between two colours, used by the compact buttons. QColor::lighter/darker change the HSL
// lightness (and, on a clamp, the saturation), so the two shades of the accent are HSL neighbours:
// the blend is done in HSL as well. Mixing the RGB channels instead would take the short way through
// grey and the glyph would visibly lose its colour halfway through the fade.
QColor blendColor(const QColor& from, const QColor& to, double t)
{
    const double k = std::clamp(t, 0.0, 1.0);
    if(k <= 0.0) {
        return from;
    }
    if(k >= 1.0) {
        return to;
    }
    // getHslF works on any QColor spec, so no spec check is needed here: the helper only ever gets
    // accents and their lighter/darker shades.
    float h1{0.0F};
    float s1{0.0F};
    float l1{0.0F};
    float a1{0.0F};
    float h2{0.0F};
    float s2{0.0F};
    float l2{0.0F};
    float a2{0.0F};
    from.getHslF(&h1, &s1, &l1, &a1);
    to.getHslF(&h2, &s2, &l2, &a2);
    // Hue is a circle: take the shorter way round, otherwise a red-to-magenta fade would sweep
    // through green.
    double dh = static_cast<double>(h2) - static_cast<double>(h1);
    if(dh > 0.5) {
        dh -= 1.0;
    }
    else if(dh < -0.5) {
        dh += 1.0;
    }
    // A hue below zero means "achromatic" (all tones of white and grey report -1). One of the two
    // shades is like that only if the accent itself is white, and then both are: the hue offset is
    // dropped rather than mixed towards -1.
    const bool achromatic = h1 < 0.0F || h2 < 0.0F;
    double h              = achromatic ? 0.0 : static_cast<double>(h1) + dh * k;
    // The hue is a circle, so the shorter way round may take it past either end of [0, 1): wrap it
    // back, or QColor::fromHslF would reject the value (a negative hue means "no hue" to it).
    if(h < 0.0) {
        h += 1.0;
    }
    else if(h >= 1.0) {
        h -= 1.0;
    }
    const double s = s1 + (static_cast<double>(s2) - s1) * k;
    const double l = l1 + (static_cast<double>(l2) - l1) * k;
    const double a = a1 + (static_cast<double>(a2) - a1) * k;
    return QColor::fromHslF(static_cast<float>(h), static_cast<float>(s), static_cast<float>(l),
                            static_cast<float>(a));
}

// 6а: the volume slider is not linear in the player's volume. The setting is a plain amplitude
// factor, while loudness is perceived roughly logarithmically, so a linear slider puts the
// comfortable listening level at the very bottom (about 5% instead of the middle). A cubic curve
// makes the middle of the slider a moderate level (about -18 dB, a common "comfortable" point)
// while 100% stays the maximum. The inverse (cube root) places the handle, so the handle sits where
// the slider position says even when the volume is changed from elsewhere, and it never jumps.
double sliderToVolume(double pos)
{
    const double p = std::clamp(pos, 0.0, 1.0);
    return p * p * p;
}

double volumeToSlider(double volume)
{
    return std::cbrt(std::clamp(volume, 0.0, 1.0));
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
    m_theme->settings()->subscribe<Settings::Core::OutputVolume>(this, [this]() {
        // A volume change from anywhere (this bar, a shortcut, another app) releases mute, so the
        // crossed-out speaker never lies about the actual level. Mute itself writes volume 0, which
        // arrives here as well, but m_muted is already set by then and stays set (see toggleMute).
        if(m_theme->settings()->value<Settings::Core::OutputVolume>() > 0.0) {
            m_muted = false;
        }
        // 6е: the slider handle is redrawn from the new volume, and the volume button's own fades are
        // left alone, so mute and hovering over the glyph do not fight over the colour.
        update();
    });

    // The compact bar is taller than the default one, and its backdrop changes with the cover.
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, [this]() {
        updateFixedHeight();
        update();
    });
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));

    m_position = player->currentPosition();

    m_volumeAnim = new QVariantAnimation(this);
    m_volumeAnim->setDuration(250);
    m_volumeAnim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_volumeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_volumeReveal = value.toDouble();
        update();
    });

    // 5д: the handles of the compact sliders grow while the pointer is on them. One animation per
    // slider, driven by a 0..1 progress value.
    const auto makeHoverAnim = [this](QVariantAnimation*& anim, double& progress) {
        anim = new QVariantAnimation(this);
        anim->setDuration(CompactHoverMs);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(anim, &QVariantAnimation::valueChanged, this, [this, &progress](const QVariant& value) {
            progress = value.toDouble();
            update();
        });
    };
    makeHoverAnim(m_seekHoverAnim, m_seekHover);
    makeHoverAnim(m_volumeHoverAnim, m_volumeHover);

    // 6е: the compact buttons have no hover circle behind the glyph any more (see drawCompactButton):
    // the colour of the glyph - and of the play/pause circle - is the whole feedback. Each button
    // carries two progress animations of its own, one for the hover shade and one for the pressed
    // shade, so entering and leaving the button both fade smoothly, and a quick press that is already
    // on its way out reverses from wherever it had got to instead of snapping.
    for(auto& btn : m_buttons) {
        makeHoverAnim(btn.hoverAnim, btn.hoverProgress);
        makeHoverAnim(btn.downAnim, btn.downProgress);
    }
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

void LowerBarWidget::saveLayoutData(QJsonObject& layout)
{
    // The key text must stay equal to CompactLayoutKey, which scans older saved layouts.
    layout["CompactLayout"_L1] = CompactLayoutVersion;
}

void LowerBarWidget::loadLayoutData(const QJsonObject& layout)
{
    // Older saved layouts carry the default bar height; GeorgiaPlugin replaces those copies.
    Q_UNUSED(layout)
}

QSize LowerBarWidget::sizeHint() const
{
    return {800, m_theme->scaleI(compact() ? CompactHeight : 120)};
}

QSize LowerBarWidget::minimumSizeHint() const
{
    return {300, m_theme->scaleI(compact() ? CompactHeight : 120)};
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
    setFixedHeight(m_theme->scaleI(compact() ? CompactHeight : 120));
}

// The compact lower bar is a column: title, artist, seekbar, transport row.
LowerBarWidget::Metrics LowerBarWidget::metrics() const
{
    Metrics m;
    const double ww    = width();
    const double wh    = height();
    m.compact          = compact();

    if(m.compact) {
        m.lowerBarHeight = wh;
        m.edgeMargin     = m_theme->scale(CompactMargin);
        m.textMargin     = m_theme->scale(10);
        // 5д: the bar is thick enough to aim at (6 px) and its handle is always visible.
        m.seekbarH       = m_theme->scale(CompactSliderH);
        m.seekbarKnob    = m_theme->scale(CompactKnobR) * 2;
        m.btnSize        = m_theme->scale(CompactButtonH);

        // The column is laid out from the bottom up: time row, transport row, then the title/artist
        // block. The panel is sized (CompactHeight) so that the four blocks and their gaps fill it;
        // whatever is left over becomes the gap above the buttons, capped at CompactMaxGap, so no
        // empty space is ever left in the middle of the bar.
        const double timeH = m_theme->scale(CompactTimeH);
        m.seekbarY         = std::round(wh - m_theme->scale(CompactBottomGap) - timeH / 2);

        const double btnH = m_theme->scale(CompactButtonH);
        m.btnY            = std::round(m.seekbarY - timeH / 2 - m_theme->scale(16) - btnH);

        const double titleH  = m_theme->scale(CompactTitleH);
        const double artistH = m_theme->scale(CompactArtistH);
        const double blockH  = titleH + artistH;
        // The leftover height, clamped to CompactMaxGap: at the default CompactHeight there is none
        // and the block sits right above the buttons (title at CompactTitleTop).
        const double slack = std::clamp(m.btnY - m_theme->scale(CompactTitleTop) - blockH, 0.0,
                                        m_theme->scale(CompactMaxGap));
        m.titleY = std::round(m.btnY - slack - blockH);
        // 6в: the two text rows are links into the library, so their boxes are computed here, where the
        // column is laid out, and used both for painting (paintCompact) and for hit testing (linkAt).
        // The full row width counts: the rows are links, and their empty tail belongs to them.
        const double textW = std::max(0.0, ww - m.edgeMargin * 2);
        m.titleRect        = {m.edgeMargin, m.titleY, textW, titleH};
        m.artistRect       = {m.edgeMargin, std::round(m.titleY + titleH), textW, artistH};

        // The seekbar row carries the elapsed time on the left and the total on the right, so the
        // bar itself is inset between them (as in the reference design). The inset uses the widest
        // text this track can produce ("00:00", or "0:00:00" past an hour), so the bar never jitters
        // while the seconds tick.
        const QFont timeFont = m_theme->helvetica(u"65 Medium"_s, m_theme->hdQhd4k(12, 13, 13));
        const QFontMetricsF timeFm{timeFont};
        const bool playing     = m_theme->isPlaying();
        const uint64_t length  = m_theme->track().duration();
        const bool hasHours    = length >= 3600000;
        const double sampleW   = timeFm.horizontalAdvance(hasHours ? u"0:00:00"_s : u"00:00"_s);
        const double leftW     = playing ? sampleW : 0.0;
        const double rightW    = (playing && length > 0) ? sampleW : 0.0;
        const double gap       = m_theme->scale(10);
        m.seekbarX = m.edgeMargin + leftW + gap;
        m.seekbarW = std::max(0.0, ww - m.edgeMargin * 2 - leftW - rightW - gap * 2);

        // * Transport row: centred on the window * //
        const int shown    = static_cast<int>(CompactButtons.size());
        // 6а: the play/pause button sits exactly on the horizontal centre of the widget and the rest
        // of the row is placed symmetrically around it. The row therefore no longer depends on the
        // volume group: the group is its own block to the right of the row and cannot pull the
        // buttons off centre.
        int playIndex{0};
        for(int i{0}; i < shown; ++i) {
            if(CompactButtons[i] == Btn::PlayPause) {
                playIndex = i;
            }
        }
        // Distance from the play button centre to the right edge of the row, used by the ladder below.
        const auto rowHalfW = [&](double step) {
            return m.btnSize / 2 + step * static_cast<double>(shown - 1 - playIndex);
        };
        // 5г: the volume group is pinned to the right edge (glyph, then slider). On a narrow window
        // the buttons close up first, then the slider shortens, and only then does the volume glyph
        // go. Descending that ladder stops as soon as the two groups are clear of each
        // other, so the slider and the buttons never overlap. With the row centred on width() / 2
        // (6а) its right half is narrower than before: the step only gives way below about 700 px,
        // the slider below about 655, and at 480 the glyph is gone and the slider is down to 80.
        const double hit      = m_theme->scale(CompactHitSize);
        const double glyphGap = m_theme->scale(CompactGlyphGap);
        const double minStep  = m_theme->scale(CompactMinStep);
        const double minVolW  = m_theme->scale(CompactMinVolumeW);
        double step           = m_theme->scale(CompactButtonStep);
        double volW           = m_theme->scale(CompactVolumeW);
        bool glyphShown       = true;
        for(int attempt{0}; attempt < 24; ++attempt) {
            const double rowR   = ww * 0.5 + rowHalfW(step);
            const double groupW = (glyphShown ? hit + glyphGap : 0.0) + volW;
            const double groupL = ww - m_theme->scale(CompactVolumeGap) - groupW;
            // A little air between the two groups; tighter than this and they read as one row.
            if(rowR + m_theme->scale(12) <= groupL) {
                break;
            }
            if(step > minStep) {
                step = std::max(minStep, step - m_theme->scale(8));
            }
            else if(volW > minVolW) {
                volW = std::max(minVolW, volW - m_theme->scale(10));
            }
            else if(glyphShown) {
                glyphShown = false;
            }
            else {
                // Nothing left on the ladder: the slider keeps giving way, so the two never touch.
                volW = std::max(0.0, volW - m_theme->scale(10));
            }
        }
        m.btnStep          = step;
        m.volumeGlyphShown = glyphShown;

        const double groupW = (glyphShown ? hit + glyphGap : 0.0) + volW;
        const double groupL = ww - m_theme->scale(CompactVolumeGap) - groupW;
        m.volumeGlyph = glyphShown ? QRectF{groupL, std::round(m.btnY + (m.btnSize - hit) / 2), hit, hit} : QRectF{};
        // The slider is drawn and grabbed on a band around its own centre line (see inVolumeBar).
        const double volH = m.seekbarH;
        const double volX = groupL + (glyphShown ? hit + glyphGap : 0.0);
        m.volumeBar = {volX, std::round(m.btnY + (m.btnSize - volH) / 2), volW, volH};
        return m;
    }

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
    const Metrics m = metrics();
    // Compact: only the transport row is shown, centred, with the play button in the middle. The
    // volume slider is a separate group pinned to the right edge (see metrics()); its glyph keeps a
    // hit area of its own, so the shared button machinery can still find it.
    if(m.compact) {
        for(auto& btn : m_buttons) {
            btn.rect = {};
        }
        // 6а: the play/pause button is centred on the horizontal centre of the widget (width() / 2)
        // and every other button of the row is placed symmetrically around it with the same step, so
        // the row never shifts left whatever the volume group on the right is doing.
        const int shown = static_cast<int>(CompactButtons.size());
        int playIndex{0};
        for(int i{0}; i < shown; ++i) {
            if(CompactButtons[i] == Btn::PlayPause) {
                playIndex = i;
            }
        }
        const double centre = width() / 2;
        const double hit    = m_theme->scale(CompactHitSize);
        int i{0};
        for(const Btn btn : CompactButtons) {
            const double cx = centre + m.btnStep * static_cast<double>(i - playIndex);
            // The play/pause button is the big circle; the others show only a glyph, on a smaller hit
            // area, centred on the same line. Both share the button centres from metrics().
            const double box = btn == Btn::PlayPause ? m.btnSize : hit;
            m_buttons[btn].rect
                = {std::round(cx - box / 2), std::round(m.btnY + (m.btnSize - box) / 2), box, box};
            ++i;
        }
        if(m.volumeGlyphShown) {
            m_buttons[Btn::Volume].rect = m.volumeGlyph;
        }
        return;
    }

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

    if(m.compact) {
        // The blurred cover covers the whole window; this panel paints its band of it.
        m_theme->backdrop()->paint(p, this);
        paintCompact(p, m);
        return;
    }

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
        // 6а: the bar shows the slider position, so the cubic curve is undone here too.
        const double fillW    = std::ceil(v.width() * volumeToSlider(volume));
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

// The compact lower bar: title, artist, a thin seekbar with a round handle, and a centred
// transport row whose play/pause button is the light-blue accent.
void LowerBarWidget::paintCompact(QPainter& p, const Metrics& m)
{
    // On the dark backdrop the cover's own accent is often too dim; compactAccent() brightens it.
    const QColor accent = m_theme->compactAccent();
    const bool playing  = m_theme->isPlaying();
    const Track& track  = m_theme->track();

    // * Title and artist * //
    const double titleSize  = m_theme->hdQhd4k(20, 22, 22);
    const double artistSize = m_theme->hdQhd4k(14, 16, 16);
    const QFont titleFont   = m_theme->helvetica(u"75 Bold"_s, titleSize);
    const QFont artistFont  = m_theme->helvetica(u"45 Light"_s, artistSize);

    const QString title  = playing ? trackTitle(track) : QString{};
    const QString artist = playing ? trackArtist(track) : QString{};

    const auto drawText = [&p](const QString& text, const QFont& font, const QColor& colour, const QRectF& box,
                               Qt::Alignment align) {
        if(text.isEmpty()) {
            return;
        }
        p.setFont(font);
        p.setPen(colour);
        const QString str = QFontMetricsF{font}.elidedText(text, Qt::ElideRight, box.width());
        p.drawText(box, static_cast<int>(align | Qt::AlignVCenter), str);
    };

    // White title and muted grey-blue artist, so both read on the darkened cover. Each line gets a
    // fixed box (CompactTitleH / CompactArtistH), so the column adds up to CompactHeight exactly.
    // 6в: the boxes come from metrics(), which is also what linkAt() tests, so what is drawn as a link
    // is exactly what answers to the pointer.
    drawText(title, titleFont, QColor{245, 247, 250}, m.titleRect, Qt::AlignLeft);
    drawText(artist, artistFont, QColor{168, 180, 196}, m.artistRect, Qt::AlignLeft);

    // * Time row: a slider with an always-visible handle, elapsed on the left, total on the right * //
    const uint64_t length = track.duration();
    const uint64_t pos    = m_seeking ? m_seekPreview : m_position;
    const double ratio    = (playing && length > 0)
                             ? std::clamp(static_cast<double>(pos) / static_cast<double>(length), 0.0, 1.0)
                             : 0.0;
    const double timeSize = m_theme->hdQhd4k(12, 13, 13);
    const QFont timeFont  = m_theme->helvetica(u"65 Medium"_s, timeSize);
    const QFontMetricsF timeFm{timeFont};
    const QString elapsed = playing ? formatTimeFloor(m_seeking ? m_seekPreview : m_position) : QString{};
    const QString total   = (playing && length > 0) ? formatTime(length) : QString{};

    // 5д: 6 px thick, 8 px while the pointer is on it, with a rounded end at each side. The row keeps
    // its place: the bar grows around its centre line, so nothing around it moves.
    const double barH   = compactSliderThickness(m, m_seekHover);
    const double barCy  = m.seekbarY;
    const double barTop = std::round(barCy - barH / 2);
    const double knobR  = compactKnobRadius(m, m_seekHover, m_seeking);

    p.setRenderHint(QPainter::Antialiasing);
    const QRectF bar{m.seekbarX, barTop, m.seekbarW, barH};
    p.setPen(Qt::NoPen);
    p.setBrush(QColor{255, 255, 255, 60});
    p.drawRoundedRect(bar, barH / 2, barH / 2);

    const double fillW = std::floor(m.seekbarW * ratio);
    if(fillW > 0) {
        p.setBrush(accent);
        p.drawRoundedRect(QRectF{m.seekbarX, barTop, fillW, barH}, barH / 2, barH / 2);
    }
    // The handle: an accent dot, always visible, brighter while dragging.
    const double knobCx = m.seekbarX + fillW;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor{0, 0, 0, 90});
    p.drawEllipse(QPointF{knobCx, barCy}, knobR + 1, knobR + 1);
    p.setBrush(m_seeking ? accentHover(accent, true) : accent);
    p.drawEllipse(QPointF{knobCx, barCy}, knobR, knobR);

    // The labels sit on the slider line, so they are centred on it too.
    const double timeH = timeFm.height();
    const double timeY = std::round(barCy - timeH / 2);
    const double leftW = timeFm.horizontalAdvance(elapsed);
    drawText(elapsed, timeFont, QColor{196, 205, 218}, QRectF{m.edgeMargin, timeY, leftW + 1, timeH}, Qt::AlignLeft);
    const double rightW = timeFm.horizontalAdvance(total);
    drawText(total, timeFont, QColor{196, 205, 218},
             QRectF{width() - m.edgeMargin - rightW - 1, timeY, rightW + 1, timeH}, Qt::AlignRight);

    // * Transport row * //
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

    for(const Btn btn : CompactButtons) {
        QString icon;
        switch(btn) {
            case Btn::Prev:
                icon = SymPrev;
                break;
            case Btn::PlayPause:
                icon = state == Player::PlayState::Playing ? SymPause : SymPlay;
                break;
            case Btn::Next:
                icon = SymNext;
                break;
            case Btn::PlaybackOrder:
                icon = orderIcon;
                break;
            default:
                break;
        }
        drawCompactButton(p, btn, icon);
    }

    // The volume glyph is not part of the transport row any more (5г): it heads the volume group
    // pinned to the right edge. It is a real button there and toggles mute (see toggleMute); on a
    // narrow window it is the first thing to go, and the slider stays.
    if(m.volumeGlyphShown) {
        drawCompactButton(p, Btn::Volume, SymVolume);
    }

    // * Volume bar: always on show in the compact layout, drawn like the seekbar * //
    {
        const QRectF& v     = m.volumeBar;
        // 6а: the handle sits at the slider position, not at the plain volume, so the cubic volume
        // curve (sliderToVolume) is undone here and the handle never jumps.
        const double volume  = std::clamp(m_theme->settings()->value<Settings::Core::OutputVolume>(), 0.0, 1.0);
        const double slider  = volumeToSlider(volume);
        const double fillW2  = std::floor(v.width() * slider);

        // 5д: the same growth as the seekbar, driven by its own hover state.
        const double volH    = compactSliderThickness(m, m_volumeHover);
        const double volTop  = std::round(v.center().y() - volH / 2);
        const double knobR2  = compactKnobRadius(m, m_volumeHover, m_volumeDrag);

        // Antialiasing has to be switched on for this part: the corners are rounded.
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor{255, 255, 255, 60});
        p.drawRoundedRect(QRectF{v.x(), volTop, v.width(), volH}, volH / 2, volH / 2);

        if(fillW2 > 0) {
            p.setBrush(accent);
            p.drawRoundedRect(QRectF{v.x(), volTop, fillW2, volH}, volH / 2, volH / 2);
        }
        // The handle, in the same accent and with the same radius as the seekbar's.
        p.setBrush(QColor{0, 0, 0, 90});
        p.drawEllipse(QPointF{v.x() + fillW2, v.center().y()}, knobR2 + 1, knobR2 + 1);
        p.setBrush(m_volumeDrag ? accentHover(accent, true) : accent);
        p.drawEllipse(QPointF{v.x() + fillW2, v.center().y()}, knobR2, knobR2);
    }
}

// Compact transport button: no circle outline, no hover background - just the glyph, which fades to
// the hovered / pressed accent shade (6е); the play/pause button gets the accent-filled circle from
// the reference design.
void LowerBarWidget::drawCompactButton(QPainter& p, int index, const QString& icon)
{
    const Button& btn = m_buttons[index];
    if(btn.rect.isEmpty() || icon.isEmpty()) {
        return;
    }
    const bool isPlay    = index == Btn::PlayPause;
    // The volume glyph is a real button again: it toggles mute (see triggerButton/toggleMute), so it
    // keeps the same hover/down feedback as the transport buttons.
    const bool isVolume  = index == Btn::Volume;
    const QColor accent  = m_theme->compactAccent();
    const double size    = btn.rect.width();
    // 5г: a 30 px glyph in a 48 px hit area. The circle (play/pause) keeps the bigger glyph.
    const double glyphSize = isPlay ? size * 0.42 : m_theme->scale(CompactGlyphSize);
    const QFont font     = m_theme->symbols(std::round(glyphSize));
    // * 6е: the colour fades * //
    // The compact layout draws no hover circle behind the glyph any more, so these two progress values
    // are the whole feedback. They are driven by the per-button animations (see startButtonFade); the
    // default layout keeps its own alpha-timer values and its own drawButton().
    const double down  = btn.downProgress;
    const double hover = btn.hoverProgress;

    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(btn.rect.topLeft());

    if(isPlay) {
        // The big accent circle of the reference design. A soft dark ring separates it from a dark
        // backdrop, where a dim cover accent would otherwise blend in.
        p.setPen(Qt::NoPen);
        p.setBrush(QColor{0, 0, 0, 90});
        p.drawEllipse(QRectF{-1, -1, size + 2, size + 2});
        // 6е: the hovered fade carries the colour, the pressed fade layers the stronger shade on top
        // of it. Both are read from the button itself, so the whole row (including the play/pause
        // circle) is drawn from one pair of values.
        QColor fill = accent;
        if(down > 0.0) {
            fill = blendColor(blendColor(accent, accentHover(accent, false), hover), accentHover(accent, true), down);
        }
        else if(hover > 0.0) {
            fill = blendColor(accent, accentHover(accent, false), hover);
        }
        p.setBrush(fill);
        p.drawEllipse(QRectF{0, 0, size, size});
    }
    // The transport buttons used to draw a translucent white circle behind the glyph here. It is
    // gone (6е): the glyph itself carries the feedback, in the same way the play/pause button does,
    // so the whole row behaves alike.

    // The glyph carries the accent; on the accent-filled play/pause circle it flips to a colour that
    // reads against that fill.
    QColor iconColour = isPlay ? GeorgiaTheme::onAccent(accent) : accent;
    if(!isPlay && down > 0.0) {
        iconColour = blendColor(blendColor(accent, accentHover(accent, false), hover), accentHover(accent, true), down);
    }
    else if(!isPlay && hover > 0.0) {
        iconColour = blendColor(accent, accentHover(accent, false), hover);
    }
    p.setFont(font);
    // Muted: the same speaker glyph is dimmed instead. U+F027 (VolumeDown) is not in Reborn-Symbols,
    // so there is no crossed-out code point to switch to, and a glyph borrowed from another font would
    // fall back to a system emoji font and look nothing like the rest of the row. The colour carries
    // both the mute state and the hover fade: the glyph is dimmed below the accent, so hover still
    // brightens it and mute still reads at a glance.
    QColor glyphColour = iconColour;
    if(isVolume && m_muted) {
        glyphColour.setAlphaF(0.45F);
    }
    p.setPen(glyphColour);
    const QRectF ink    = QFontMetricsF{font}.tightBoundingRect(icon);
    const double nudge  = icon == SymPlay ? ink.width() * 0.08 : 0.0;
    const QPointF origin{size / 2 - ink.width() / 2 - ink.left() + nudge, size / 2 - ink.height() / 2 - ink.top()};
    p.drawText(origin, icon);
    p.restore();
}

bool LowerBarWidget::compact() const
{
    return m_theme->compactMode();
}

// 6в: which text row of the compact bar the pointer is on. The rows are only links while a track is
// active (the bar shows nothing there otherwise), and only in the compact layout, which is the only
// one that draws them as a column. The boxes come from metrics(), the same ones paintCompact uses.
LowerBarWidget::Link LowerBarWidget::linkAt(const QPointF& pos) const
{
    if(!compact() || !m_theme->isPlaying() || !m_theme->track().isValid()) {
        return NoLink;
    }
    const Metrics m = metrics();
    if(m.artistRect.contains(pos)) {
        return ArtistLink;
    }
    if(m.titleRect.contains(pos)) {
        return TitleLink;
    }
    return NoLink;
}

// 6в: the artist line / the track title switched the view to the Library page. The theme owns that
// state (it also closes Details, Lyrics and the compact playlist page), so the click only has to ask
// it; the library widget then reveals the artist or the album through libraryArtistRequested /
// libraryAlbumRequested, which MainPanelWidget has wired to it.
void LowerBarWidget::openLibraryLink(Link link)
{
    const Track& track = m_theme->track();
    if(link == ArtistLink) {
        m_theme->showArtistInLibrary(track);
    }
    else if(link == TitleLink) {
        m_theme->showAlbumInLibrary(track);
    }
}

// 5д: the pointer entered or left a slider. The handle grows to its hover size over CompactHoverMs;
// leaving reverses it. Dragging does not go through here: it pins the handle at the drag size.
void LowerBarWidget::startBarHover(QVariantAnimation* anim, double& progress, bool& state, bool on)
{
    if(state == on) {
        return;
    }
    state = on;
    anim->stop();
    anim->setStartValue(progress);
    anim->setEndValue(on ? 1.0 : 0.0);
    anim->start();
}

// The handle radius and the bar thickness of a compact slider, interpolated over the hover progress:
// radius 6 -> 9 (or 10 while dragging), thickness 6 -> 8. Both sliders share the sizes, so the
// geometry is computed in one place and only the progress differs.
double LowerBarWidget::compactKnobRadius(const Metrics& m, double hover, bool dragging) const
{
    const double idle   = m.seekbarKnob / 2;
    const double target = m_theme->scale(dragging ? CompactKnobDragR : CompactKnobHoverR);
    return dragging ? target : idle + (target - idle) * hover;
}

double LowerBarWidget::compactSliderThickness(const Metrics& m, double hover) const
{
    const double idle   = m.seekbarH;
    const double target = m_theme->scale(CompactSliderHoverH);
    return idle + (target - idle) * hover;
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
    // 6е: the compact row is animated by fade progress, not by the alpha timer (which steps in rather
    // coarse 40/255 ticks and would leave a visible jolt at the end). Routing the compact row here
    // keeps every caller - the pointer move, the press, the release and leaveEvent - working
    // unchanged, and the alpha timer is left to the default layout alone.
    if(compact()) {
        for(int i{0}; i < Btn::Count; ++i) {
            const int newState = i == index ? state : 0;
            if(m_buttons[i].fadeState != newState) {
                m_buttons[i].fadeState = newState;
                startButtonFade(i, newState);
            }
        }
        return;
    }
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

// 6е: one fade step of the compact row. The hovered fade is the one that carries the colour away from
// the idle accent; the pressed fade layers the stronger pressed shade on top of it. Both are animated
// towards the wanted state from wherever they had got to, so a fast pointer that leaves the button
// mid-flight reverses the fade instead of snapping, and pressing a button that is still fading in
// continues from the hovered shade rather than starting over from the base colour.
void LowerBarWidget::startButtonFade(int index, int state)
{
    Button& btn = m_buttons[index];
    if(!btn.hoverAnim || !btn.downAnim) {
        return;
    }
    btn.hoverAnim->stop();
    btn.hoverAnim->setStartValue(btn.hoverProgress);
    btn.hoverAnim->setEndValue(state == 0 ? 0.0 : 1.0);
    btn.hoverAnim->start();

    btn.downAnim->stop();
    btn.downAnim->setStartValue(btn.downProgress);
    btn.downAnim->setEndValue(state == 2 ? 1.0 : 0.0);
    btn.downAnim->start();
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
    if(m.compact) {
        // 5д: the pointer only has to be within 12 px of the slider's centre line to grab it (or to
        // grow its handle). Horizontally the band is widened by the handle radius, so the handle
        // itself stays grabbable at either end.
        const double pad = m_theme->scale(12);
        const double r   = m_theme->scale(CompactKnobDragR);
        const QRectF area{m.seekbarX - r, m.seekbarY - pad, m.seekbarW + r * 2, pad * 2};
        return area.contains(pos);
    }
    // Georgia's ProgressBar.mouseInThis is generous vertically
    const QRectF area{m.seekbarX, m.seekbarY - m_theme->scale(4), m.seekbarW, m.seekbarH + m_theme->scale(8)};
    return area.contains(pos);
}

bool LowerBarWidget::inVolumeBar(const QPointF& pos) const
{
    const Metrics m = metrics();
    if(m.compact) {
        // 5д: the same 12 px band as the seekbar, around the slider's centre line.
        const double pad = m_theme->scale(12);
        const double r   = m_theme->scale(CompactKnobDragR);
        const QRectF area{m.volumeBar.x() - r, m.volumeBar.center().y() - pad, m.volumeBar.width() + r * 2, pad * 2};
        return area.contains(pos);
    }
    return m.volumeBar.adjusted(-m.volumeBar.width() * 0.5, -m_theme->scale(6), m.volumeBar.width() * 0.5,
                                m_theme->scale(6))
        .contains(pos);
}

void LowerBarWidget::seekTo(double x)
{
    const Metrics m      = metrics();
    const uint64_t len   = m_theme->track().duration();
    if(m.seekbarW <= 0) {
        return;
    }
    const double ratio   = std::clamp((x - m.seekbarX) / m.seekbarW, 0.0, 1.0);
    m_seekPreview        = static_cast<uint64_t>(ratio * static_cast<double>(len));
    update();
}

void LowerBarWidget::setVolumeFromX(double x)
{
    const Metrics m = metrics();
    const double pos = std::clamp((x - m.volumeBar.x()) / m.volumeBar.width(), 0.0, 1.0);
    // Moving the slider by hand ends mute: the value it is set to is now the level the player should
    // play at, so the saved "before mute" position is dropped and the glyph shows a speaker again.
    // Without the drop, a later click on the glyph at volume 0 would jump back to a level the person
    // had already left behind.
    m_muted            = false;
    m_volumeBeforeMute = 0;
    // 6а: the slider position is converted through the cubic curve, so the middle of the slider
    // is a moderate listening level and the right end stays the maximum.
    m_theme->settings()->set<Settings::Core::OutputVolume>(sliderToVolume(pos));
}

// Mute on the compact volume glyph. The player has no mute setting of its own in this theme, so mute
// is "volume 0 plus the slider position that was in use": the first click remembers the position and
// sets 0, the second one puts the remembered position back. Clicking at volume 0 without a remembered
// position unmutes to the middle of the slider (0.5 as a slider position, i.e. 12.5% of the range),
// so the glyph always does something audible.
void LowerBarWidget::toggleMute()
{
    auto* settings = m_theme->settings();
    const double volume = std::clamp(settings->value<Settings::Core::OutputVolume>(), 0.0, 1.0);
    if(!m_muted && volume > 0.0) {
        m_volumeBeforeMute = volumeToSlider(volume);
        m_muted            = true;
        settings->set<Settings::Core::OutputVolume>(0.0);
        // The slider fades from where it was to the left end and the glyph picks up the muted look
        // (the dimmed speaker in drawCompactButton), so both change together.
        update();
        return;
    }
    // Restore: the saved slider position, or the middle of the slider when nothing was saved.
    const double slider = m_volumeBeforeMute > 0.0 ? m_volumeBeforeMute : 0.5;
    m_muted             = false;
    settings->set<Settings::Core::OutputVolume>(sliderToVolume(slider));
    update();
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
            // In the compact layout the slider is always on show, so the glyph became the mute toggle
            // there. The default layout keeps the old behaviour: the glyph slides the volume bar out.
            if(compact()) {
                toggleMute();
                break;
            }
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
    else if(compact()) {
        // 6е: the pointer moved while the mouse button is still down. Either it slid off the pressed
        // button - the fade back to the idle shade starts right here, without waiting for a release
        // event that may be seconds away - or it came back onto it, and the pressed shade is picked
        // up again. setButtonState() ignores a state the button is already heading to, so neither
        // case restarts a fade on every single pointer move.
        setButtonState(m_pressedButton, hovered == m_pressedButton ? 2 : 0);
    }

    // 5д: the handles grow while the pointer is on their slider. Dragging pins them instead.
    if(compact()) {
        const bool overSeek   = inSeekbar(pos);
        const bool overVolume = inVolumeBar(pos);
        if(!m_seeking) {
            startBarHover(m_seekHoverAnim, m_seekHover, m_seekHovering, overSeek);
        }
        if(!m_volumeDrag) {
            startBarHover(m_volumeHoverAnim, m_volumeHover, m_volumeHovering, overVolume);
        }
    }

    // The volume glyph is a real button in both layouts (mute toggle in the compact one, the bar
    // slide-out in the default one), so it gets the "clickable" hand from the hovered check below.
    // The slider band next to it stays clickable as well.
    // 6в: the title and artist rows of the compact bar are links into the library, so they get the
    // same hand cursor (only while a track is active: they are empty otherwise).
    const bool clickable = hovered >= 0 || linkAt(pos) != NoLink || inSeekbar(pos)
                        || ((compact() || m_showVolumeBar) && inVolumeBar(pos));
    setCursor(clickable ? Qt::PointingHandCursor : Qt::ArrowCursor);
    FyWidget::mouseMoveEvent(event);
}

void LowerBarWidget::mousePressEvent(QMouseEvent* event)
{
    if(event->button() != Qt::LeftButton) {
        FyWidget::mousePressEvent(event);
        return;
    }
    // A new press always replaces the pending one: a link press whose release never arrived (the
    // pointer left the widget) must not open on a later release over the same row.
    m_pressedLink = NoLink;
    const QPointF pos = event->position();
    const int btn     = buttonAt(pos);
    if(btn >= 0) {
        m_pressedButton = btn;
        setButtonState(btn, 2);
        return;
    }
    if((compact() || m_showVolumeBar) && inVolumeBar(pos)) {
        m_volumeDrag = true;
        // 5д: the handle is pinned at the drag size while the slider is held.
        startBarHover(m_volumeHoverAnim, m_volumeHover, m_volumeHovering, false);
        setVolumeFromX(pos.x());
        return;
    }
    if(inSeekbar(pos) && m_theme->isPlaying() && m_theme->player()->currentTrackSeekable()) {
        m_seeking = true;
        startBarHover(m_seekHoverAnim, m_seekHover, m_seekHovering, false);
        seekTo(pos.x());
        return;
    }

    // 6в: the artist line and the track title are links into the library. The link opens on release,
    // over the same row, so a press that slides away or turns into a drag does nothing - the same
    // press-and-release contract the transport buttons use.
    if(const Link link = linkAt(pos); link != NoLink) {
        m_pressedLink = link;
        return;
    }

    // Time area toggles elapsed/remaining (Georgia 'PlaybackTime' button).
    // The compact bar has no time area above the seekbar, so the toggle is default-layout only.
    const Metrics m = metrics();
    if(!m.compact && pos.x() > width() * 0.75 && pos.y() < m.seekbarY) {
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
        // The handle drops from the drag size back to the hover size, not to the idle one.
        if(compact()) {
            startBarHover(m_seekHoverAnim, m_seekHover, m_seekHovering, inSeekbar(pos));
        }
        update();
        return;
    }
    if(m_volumeDrag) {
        m_volumeDrag = false;
        if(compact()) {
            startBarHover(m_volumeHoverAnim, m_volumeHover, m_volumeHovering, inVolumeBar(pos));
        }
        update();
        return;
    }
    if(m_pressedButton >= 0) {
        const int pressed = m_pressedButton;
        m_pressedButton   = -1;
        const int over    = buttonAt(pos);
        // 6е: this call drops the pressed shade everywhere and hands the hovered shade to the button
        // under the pointer, so the fade back starts on the release itself - it is not put off by a
        // leaveEvent that only arrives once the pointer is somewhere else entirely.
        setButtonState(over, over >= 0 ? 1 : 0);
        if(over == pressed) {
            triggerButton(pressed);
        }
        return;
    }
    // 6в: the link opens only when the release lands on the row the press did.
    if(m_pressedLink != NoLink) {
        const Link pressed = m_pressedLink;
        m_pressedLink      = NoLink;
        if(linkAt(pos) == pressed) {
            openLibraryLink(pressed);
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
    if(buttonAt(pos) == Btn::Volume || ((compact() || m_showVolumeBar) && inVolumeBar(pos))) {
        // The wheel is a manual volume change as well, so it releases mute (the glyph stops showing
        // the crossed-out speaker) and the saved "before mute" position is no longer relevant.
        m_muted = false;
        // 6а: the notch moves the slider position, then the same curve maps it back to the volume,
        // so the wheel and the handle feel the same at every level.
        const double v = m_theme->settings()->value<Settings::Core::OutputVolume>();
        m_theme->settings()->set<Settings::Core::OutputVolume>(
            sliderToVolume(std::clamp(volumeToSlider(v) + steps * 0.02, 0.0, 1.0)));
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
    // 5д: the pointer left the bar, so both handles shrink back (the last position decides nothing
    // here: leaveEvent has no position, and the pointer is outside the widget).
    if(compact()) {
        startBarHover(m_seekHoverAnim, m_seekHover, m_seekHovering, false);
        startBarHover(m_volumeHoverAnim, m_volumeHover, m_volumeHovering, false);
    }
    FyWidget::leaveEvent(event);
}
} // namespace Fooyin::Georgia
