#include "topmenuwidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"

#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <gui/guiconstants.h>
#include <gui/trackselectioncontroller.h>
#include <gui/guisettings.h>
#include <utils/settings/settingsmanager.h>
#include <utils/actions/actioncontainer.h>
#include <utils/actions/actionmanager.h>

#include <QActionGroup>
#include <QApplication>

#include <array>
#include <QJsonObject>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QTimerEvent>
#include <QWindow>

using namespace Qt::StringLiterals;

namespace {
constexpr int HoverInStep  = 40;
constexpr int HoverOutStep = 15;
constexpr int DownInStep   = 100;
constexpr int DownOutStep  = 50;
constexpr int TimerDelay   = 25;

const QString Hamburger{QChar{0x2630}};
const QString MenuKey{u"Menu"_s};
const QString MinimizeKey{u"Minimize"_s};
const QString MaximizeKey{u"Maximize"_s};
const QString CloseKey{u"Close"_s};
const QString OptionsKey{u"Options"_s};
const QString BiographyKey{u"Biography"_s};
const QString PlaylistKey{u"Playlist"_s};
const QString RatingKey{u"Rating"_s};

// Expanded top menu buttons. The system Library menu is intentionally absent: the panel already
// has its own Library button, and the menu's actions are offered from Options instead (see openMenu).
struct MenuButton
{
    const char* label;
    const char* menuId;
};
constexpr std::array MenuButtons{
    MenuButton{"File", Fooyin::Constants::Menus::File},         MenuButton{"Edit", Fooyin::Constants::Menus::Edit},
    MenuButton{"View", Fooyin::Constants::Menus::View},         MenuButton{"Layout", Fooyin::Constants::Menus::Layout},
    MenuButton{"Playback", Fooyin::Constants::Menus::Playback}, MenuButton{"Help", Fooyin::Constants::Menus::Help},
};

bool isMenuButton(const QString& key)
{
    return key.startsWith("menu:"_L1) || key == OptionsKey;
}

bool isCaption(const QString& key)
{
    return key == MinimizeKey || key == MaximizeKey || key == CloseKey;
}

QString captionGlyph(const QString& key)
{
    if(key == MinimizeKey) {
        return QString{QChar{0xF2D1}};
    }
    if(key == MaximizeKey) {
        return QString{QChar{0xF2D0}};
    }
    return QString{QChar{0xF2D2}};
}

constexpr int ResizeMargin = 6;
} // namespace

namespace Fooyin::Georgia {
TopMenuWidget::TopMenuWidget(GeorgiaTheme* theme, ActionManager* actionManager, TrackSelectionController* selection,
                             MusicLibrary* library, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
    , m_actionManager{actionManager}
    , m_selection{selection}
    , m_library{library}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(m_theme->scaleI(40));

    m_buttons.push_back({MenuKey, u"Menu"_s});
    for(const auto& btn : MenuButtons) {
        m_buttons.push_back({u"menu:"_s + QString::fromLatin1(btn.menuId), QString::fromLatin1(btn.label)});
    }
    m_buttons.push_back({OptionsKey, OptionsKey});
    for(const QString& key : {u"Details"_s, u"Library"_s, u"Biography"_s, u"Lyrics"_s, RatingKey}) {
        m_buttons.push_back({key, key});
    }
    for(const QString& key : {MinimizeKey, MaximizeKey, CloseKey}) {
        m_buttons.push_back({key, captionGlyph(key)});
    }
    // Compact layout: the same slot keeps the "Playlist" label and opens the Up Next page instead of Biography.
    updatePanelButtons();

    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, [this]() {
        updatePanelButtons();
        update();
    });
    // the backdrop crossfades on a track change
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));

    m_expandAnim = new QVariantAnimation(this);
    m_expandAnim->setDuration(250);
    m_expandAnim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_expandAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_expandProgress = value.toDouble();
        update();
    });
}

QString TopMenuWidget::name() const
{
    return u"Georgia Top Menu"_s;
}

QString TopMenuWidget::layoutName() const
{
    return u"GeorgiaTopMenu"_s;
}

void TopMenuWidget::saveLayoutData(QJsonObject& layout)
{
    layout["RestoreMenuBar"_L1] = m_restoreMenuBar;
    if(m_savedMargin.isValid()) {
        layout["SavedLayoutMargin"_L1] = m_savedMargin.toInt();
    }
}

void TopMenuWidget::loadLayoutData(const QJsonObject& layout)
{
    m_restoreMenuBar = layout.value("RestoreMenuBar"_L1).toBool(m_restoreMenuBar);
    if(layout.contains("SavedLayoutMargin"_L1)) {
        m_savedMargin = layout.value("SavedLayoutMargin"_L1).toInt();
    }
}

void TopMenuWidget::showEvent(QShowEvent* event)
{
    FyWidget::showEvent(event);
    if(!m_filterInstalled) {
        qApp->installEventFilter(this);
        m_filterInstalled = true;
    }
    hideFooyinMenuBar(true);
    zeroLayoutMargin(true);
    // The frameless flag is only ever set before the window is first shown (GeorgiaPlugin);
    // changing window flags on a mapped window kills the Wayland connection.
    m_framelessApplied = window()->windowFlags().testFlag(Qt::FramelessWindowHint);
    m_hideTitleBar     = m_theme->settings()->fileValue(QString::fromLatin1(HideTitleBarKey), true).toBool();
#ifdef GEORGIA_DEV_HOOKS // headless test hooks (cmake -DGEORGIA_DEV_HOOKS=ON)
    if(qEnvironmentVariableIsSet("GEORGIA_SNAPSHOT_EXPAND_MENU")) { // development aid for headless checks
        setExpanded(true);
    }
    if(qEnvironmentVariableIsSet("GEORGIA_TEST_RATING")) { // development aid: 4 stars for the playing track
        QTimer::singleShot(4000, this, [this]() {
            Track t = m_theme->player()->currentTrack();
            if(t.isValid() && m_library) {
                t.setRating(4.0F / 5.0F);
                m_library->updateTrackStats(TrackList{t}, Track::Stat::Rating);
            }
        });
    }
    if(qEnvironmentVariableIsSet("GEORGIA_TEST_MINIMIZE")) { // development aid: minimise/restore cycle
        QTimer::singleShot(1500, this, [this]() { triggerCaption(MinimizeKey); });
        QTimer::singleShot(3000, this, [this]() { window()->showNormal(); });
        QTimer::singleShot(4500, this, [this]() { triggerCaption(MinimizeKey); });
    }
#endif
}

// Georgia replaces foobar2000's menu bar with its own top menu
void TopMenuWidget::hideFooyinMenuBar(bool hide)
{
    SettingsManager* settings = m_theme->settings();
    if(hide) {
        if(settings->value<Settings::Gui::ShowMenuBar>()) {
            settings->set<Settings::Gui::ShowMenuBar>(false);
            m_restoreMenuBar = true;
        }
    }
    else if(m_restoreMenuBar) {
        settings->set<Settings::Gui::ShowMenuBar>(true);
        m_restoreMenuBar = false;
    }
}

void TopMenuWidget::setExpanded(bool expanded)
{
    if(m_expanded != expanded) {
        m_expanded = expanded;
        if(!expanded) {
            m_collapseTimer.stop();
        }
        setButtonState(-1, 0);
        m_expandAnim->stop();
        m_expandAnim->setStartValue(m_expandProgress);
        m_expandAnim->setEndValue(expanded ? 1.0 : 0.0);
        m_expandAnim->start();
    }
}

// Georgia's panels touch the window edges; fooyin pads its layout by the style margin
void TopMenuWidget::zeroLayoutMargin(bool zero)
{
    SettingsManager* settings  = m_theme->settings();
    const QString key           = u"Interface/EditableLayoutMargin"_s;
    if(zero) {
        const QVariant current = settings->value(key);
        if(current.isValid() && current.toInt() != 0) {
            m_savedMargin = current;
            settings->set(key, 0);
        }
    }
    else if(m_savedMargin.isValid()) {
        settings->set(key, m_savedMargin);
        m_savedMargin = {};
    }
}

// Compact layout: the panel button that sits where Biography does keeps the "Playlist" label and
// opens the Up Next page instead. Biography itself is untouched: turning compact mode off restores
// its button and its panel.
void TopMenuWidget::updatePanelButtons()
{
    const bool compact = m_theme->compactMode();
    for(auto& btn : m_buttons) {
        if(compact && btn.key == BiographyKey) {
            btn.key   = PlaylistKey;
            btn.label = PlaylistKey;
        }
        else if(!compact && btn.key == PlaylistKey) {
            btn.key   = BiographyKey;
            btn.label = BiographyKey;
        }
    }
}

// Compact layout: Rating has no panel of its own and is dropped from the top menu, so the remaining
// buttons (Details, Library, Playlist, Lyrics) close their ranks and stay centred. The button object
// and its openMenu() branch are untouched: turning compact mode off puts Rating back where it was.
bool TopMenuWidget::panelButtonHidden(const QString& key) const
{
    return m_theme->compactMode() && key == RatingKey;
}

TopMenuWidget::~TopMenuWidget()
{
    // Destroyed while the window is still shown => the user switched to another layout:
    // give back fooyin's menu bar and layout margin. (On shutdown the window is already hidden.)
    if(QWidget* win = window(); win && win != this && win->isVisible()) {
        hideFooyinMenuBar(false);
        zeroLayoutMargin(false);
    }
    if(m_filterInstalled) {
        qApp->removeEventFilter(this);
    }
    if(m_overrideCursor) {
        QApplication::restoreOverrideCursor();
    }
}

Qt::Edges TopMenuWidget::edgesAt(const QPoint& globalPos) const
{
    const QWidget* win = window();
    if(!win || win->isMaximized() || win->isFullScreen()) {
        return {};
    }
    const QPoint pos = win->mapFromGlobal(globalPos);
    Qt::Edges edges;
    if(pos.x() <= ResizeMargin) {
        edges |= Qt::LeftEdge;
    }
    if(pos.x() >= win->width() - ResizeMargin) {
        edges |= Qt::RightEdge;
    }
    if(pos.y() <= ResizeMargin) {
        edges |= Qt::TopEdge;
    }
    if(pos.y() >= win->height() - ResizeMargin) {
        edges |= Qt::BottomEdge;
    }
    return edges;
}

// Resizing a frameless window from its borders
bool TopMenuWidget::eventFilter(QObject* watched, QEvent* event)
{
    const auto type = event->type();
    if(type != QEvent::MouseMove && type != QEvent::MouseButtonPress) {
        return false;
    }
    auto* widget = qobject_cast<QWidget*>(watched);
    if(!widget || widget->window() != window()) {
        return false;
    }
    auto* mouse = static_cast<QMouseEvent*>(event);

    // Expanded menu collapses back to "☰ Menu" 3s after the mouse leaves the top area
    if(m_expanded && type == QEvent::MouseMove) {
        const QPoint local = mapFromGlobal(mouse->globalPosition().toPoint());
        if(local.y() > height() * 2) {
            if(!m_collapseTimer.isActive()) {
                m_collapseTimer.start(3000, this);
            }
        }
        else {
            m_collapseTimer.stop();
        }
    }

    if(!m_framelessApplied) {
        return false;
    }
    const Qt::Edges edges = edgesAt(mouse->globalPosition().toPoint());

    if(type == QEvent::MouseMove && mouse->buttons() == Qt::NoButton) {
        Qt::CursorShape shape{Qt::ArrowCursor};
        if((edges & Qt::LeftEdge && edges & Qt::TopEdge) || (edges & Qt::RightEdge && edges & Qt::BottomEdge)) {
            shape = Qt::SizeFDiagCursor;
        }
        else if((edges & Qt::RightEdge && edges & Qt::TopEdge) || (edges & Qt::LeftEdge && edges & Qt::BottomEdge)) {
            shape = Qt::SizeBDiagCursor;
        }
        else if(edges & (Qt::LeftEdge | Qt::RightEdge)) {
            shape = Qt::SizeHorCursor;
        }
        else if(edges & (Qt::TopEdge | Qt::BottomEdge)) {
            shape = Qt::SizeVerCursor;
        }
        if(edges && !m_overrideCursor) {
            QApplication::setOverrideCursor(shape);
            m_overrideCursor = true;
        }
        else if(edges && m_overrideCursor) {
            QApplication::changeOverrideCursor(shape);
        }
        else if(!edges && m_overrideCursor) {
            QApplication::restoreOverrideCursor();
            m_overrideCursor = false;
        }
        return false;
    }

    if(type == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton && edges) {
        if(QWindow* handle = window()->windowHandle()) {
            handle->startSystemResize(edges);
            return true;
        }
    }
    return false;
}

void TopMenuWidget::triggerCaption(const QString& key)
{
    QWidget* win = window();
    if(key == MinimizeKey) {
        win->showMinimized();
    }
    else if(key == MaximizeKey) {
        win->isMaximized() ? win->showNormal() : win->showMaximized();
    }
    else if(key == CloseKey) {
        win->close();
    }
}

void TopMenuWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if(event->button() == Qt::LeftButton && buttonAt(event->position()) < 0 && m_framelessApplied) {
        triggerCaption(MaximizeKey);
        return;
    }
    FyWidget::mouseDoubleClickEvent(event);
}

QSize TopMenuWidget::sizeHint() const
{
    return {800, m_theme->scaleI(40)};
}

QSize TopMenuWidget::minimumSizeHint() const
{
    return {200, m_theme->scaleI(40)};
}

QFont TopMenuWidget::menuFont() const
{
    // grFont.topMenu = Font('Segoe UI Semibold', menuFontSize (12))
    return m_theme->font(u"Segoe UI"_s, u"Semibold"_s, 12);
}

QFont TopMenuWidget::captionFont() const
{
    return m_theme->symbols(12);
}

void TopMenuWidget::layoutButtons()
{
    const QFont font = menuFont();
    const QFontMetricsF fm{font};
    const QFontMetricsF captionFm{captionFont()};
    const double topMenuHeight = height();

    // Button images: w = CalcTextWidth + SCALE(20), h = CalcTextHeight + SCALE(5)
    const auto sizeFor = [&](const Button& btn) {
        const bool compact = btn.key == MenuKey;
        const double w     = std::floor((compact ? captionFm.horizontalAdvance(Hamburger) + fm.horizontalAdvance(u" Menu"_s)
                                                 : fm.horizontalAdvance(btn.label))
                                        + m_theme->scale(20));
        double h           = std::floor(fm.height() + m_theme->scale(5));
        if(m_theme->resolution() == GeorgiaTheme::Res::UHD) {
            h += 10;
        }
        return QSizeF{w, h};
    };

    const double h = sizeFor(m_buttons.front()).height();
    const double y = std::floor(topMenuHeight * 0.5 - h * 0.5);
    double x       = m_theme->scale(10);

    // ☰ Menu stays; the menu buttons slide open to its right
    for(auto& btn : m_buttons) {
        if(btn.key == MenuKey) {
            const QSizeF size = sizeFor(btn);
            btn.rect          = {x, y, size.width(), size.height()};
            x += size.width();
        }
    }
    m_menuStartX = x;
    double mx{x};
    for(auto& btn : m_buttons) {
        if(isMenuButton(btn.key)) {
            const QSizeF size = sizeFor(btn);
            btn.rect          = m_expandProgress > 0 ? QRectF{mx, y, size.width(), size.height()} : QRectF{};
            mx += size.width();
        }
    }
    m_menuFullW = mx - m_menuStartX;
    x += m_menuFullW * m_expandProgress;

    double total{0};
    const auto isPanel = [](const Button& b) {
        return b.key != MenuKey && !isMenuButton(b.key) && !isCaption(b.key);
    };
    for(const auto& btn : m_buttons) {
        if(isPanel(btn) && !panelButtonHidden(btn.key)) {
            total += sizeFor(btn).width();
        }
    }
    // topMenuAlignment 'center', unless the expanded menu reaches into the centre
    const double centredX = std::round((width() - total) / 2);
    double panelX         = centredX > x ? centredX : x;
    for(size_t i{0}; i < m_buttons.size(); ++i) {
        if(!isPanel(m_buttons[i])) {
            continue;
        }
        // Hidden buttons get an empty rect: paintEvent and buttonAt() skip those on their own
        if(panelButtonHidden(m_buttons[i].key)) {
            m_buttons[i].rect = {};
            continue;
        }
        const QSizeF size = sizeFor(m_buttons[i]);
        m_buttons[i].rect = {panelX, y, size.width(), size.height()};
        panelX += size.width();
    }

    // _createTopMenuCaptionButtons: square buttons, CalcTextHeight + SCALE(10)
    const double btnSize = std::floor(captionFm.height() + m_theme->scale(10));
    const double total3  = btnSize * 3 + 2;
    double cx            = width() - total3 - m_theme->scale(10);

    // Narrow window with the menu open: drop panel buttons that would run into the caption buttons
    const double limit = m_framelessApplied ? cx - m_theme->scale(10) : width() - m_theme->scale(10);
    for(auto& btn : m_buttons) {
        if(isPanel(btn) && !btn.rect.isEmpty() && btn.rect.right() > limit) {
            btn.rect = {};
        }
    }
    const double cy      = std::floor(topMenuHeight * 0.5 - btnSize * 0.5);
    for(auto& btn : m_buttons) {
        if(isCaption(btn.key)) {
            btn.rect = m_framelessApplied ? QRectF{cx, cy, btnSize, btnSize} : QRectF{};
            cx += btnSize;
        }
    }
}

void TopMenuWidget::paintEvent(QPaintEvent* /*event*/)
{
    layoutButtons();

    QPainter p{this};
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    if(compact) {
        // The blurred cover covers the whole window; this panel paints its band of it.
        m_theme->backdrop()->paint(p, this);
    }
    else {
        p.fillRect(rect(), pal.g(u"bg"_s));
    }

    const QFont font    = menuFont();
    const QFont caption = captionFont();
    const double arc    = m_theme->scale(4);
    const double lineW  = m_theme->scale(2);
    const double half   = m_theme->scale(1);

    // * PANEL TOP SHADOW (drawPanelShadows: just above the panels) * //
    // On the backdrop there is no panel boundary to shade.
    if(!compact) {
        const QColor shadow = pal.g(u"shadow"_s, QColor{0, 0, 0, 40});
        QColor transparent  = shadow;
        transparent.setAlpha(0);
        const double shadowH = m_theme->resolution() == GeorgiaTheme::Res::UHD ? 10 : 6;
        QLinearGradient grad{0, height() - shadowH, 0, static_cast<double>(height())};
        grad.setColorAt(0, transparent);
        grad.setColorAt(1, shadow);
        p.fillRect(QRectF{0, height() - shadowH, static_cast<double>(width()), shadowH}, grad);
    }

    for(const Button& btn : m_buttons) {
        if(btn.rect.isEmpty()) {
            continue;
        }
        p.save();
        if(isMenuButton(btn.key)) {
            p.setClipRect(QRectF{m_menuStartX, 0, m_menuFullW * m_expandProgress, static_cast<double>(height())});
            p.setOpacity(m_expandProgress);
        }
        const double w = btn.rect.width();
        const double h = btn.rect.height();

        // Buttons._drawTopMenuButton (styleTopMenuButtons 'default'), layered per state image
        const auto drawLayer = [&](bool withRect, const QColor& rectColour, const QColor& textColour, double opacity) {
            if(opacity <= 0) {
                return;
            }
            p.save();
            p.setOpacity(p.opacity() * opacity);
            p.translate(btn.rect.topLeft());
            if(withRect) {
                p.setPen(QPen{rectColour, 1});
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF{half, half, w - lineW, h - lineW}, arc, arc);
            }
            p.setPen(textColour);
            if(btn.key == MenuKey) {
                const QFontMetricsF cfm{caption};
                const double space      = cfm.horizontalAdvance(u' ');
                const double icoW       = cfm.horizontalAdvance(Hamburger);
                const double hamburgerW = icoW + space;
                const double padding    = space * (m_theme->resolution() == GeorgiaTheme::Res::UHD ? 1.5 : 1.0);
                const double hamburgerX = std::round(hamburgerW) - padding;
                p.setFont(caption);
                p.drawText(QRectF{hamburgerX, m_theme->resolution() == GeorgiaTheme::Res::UHD ? 2.0 : 0.0, hamburgerW, h},
                           Qt::AlignCenter, Hamburger);
                p.setFont(font);
                p.drawText(QRectF{hamburgerW * 1.25, 0, w - hamburgerW, h}, Qt::AlignCenter, btn.label);
            }
            else if(isCaption(btn.key)) {
                p.setFont(caption);
                p.drawText(QRectF{0, m_theme->resolution() == GeorgiaTheme::Res::UHD ? 1.0 : 0.0, w, h}, Qt::AlignCenter,
                           btn.label);
            }
            else {
                p.setFont(font);
                p.drawText(QRectF{0, 0, w, h}, Qt::AlignCenter, btn.label);
            }
            p.restore();
        };

        drawLayer(false, {}, pal.g(u"menuTextNormal"_s), 1.0);
        drawLayer(true, pal.g(u"menuRectHovered"_s), pal.g(u"menuTextHovered"_s), btn.hoverAlpha / 255.0);
        drawLayer(true, pal.g(u"menuRectDown"_s), pal.g(u"menuTextDown"_s), btn.downAlpha / 255.0);
        p.restore();
    }
}

int TopMenuWidget::buttonAt(const QPointF& pos) const
{
    for(size_t i{0}; i < m_buttons.size(); ++i) {
        if(m_buttons[i].rect.contains(pos)) {
            if(isMenuButton(m_buttons[i].key) && m_expandProgress < 1.0) {
                continue;
            }
            return static_cast<int>(i);
        }
    }
    return -1;
}

void TopMenuWidget::setButtonState(int index, int state)
{
    for(size_t i{0}; i < m_buttons.size(); ++i) {
        const int newState = static_cast<int>(i) == index ? state : 0;
        if(m_buttons[i].state != newState) {
            m_buttons[i].state = newState;
            if(!m_alphaTimer.isActive()) {
                m_alphaTimer.start(TimerDelay, this);
            }
        }
    }
}

void TopMenuWidget::timerEvent(QTimerEvent* event)
{
    if(event->timerId() == m_collapseTimer.timerId()) {
        setExpanded(false);
        return;
    }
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
            default:
                btn.downAlpha  = std::min(255, btn.downAlpha + DownInStep);
                btn.hoverAlpha = std::max(0, btn.hoverAlpha - DownInStep);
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

void TopMenuWidget::openMenu(int index)
{
    if(index < 0) {
        return;
    }
    const Button& btn = m_buttons[index];
    if(isCaption(btn.key)) {
        triggerCaption(btn.key);
        return;
    }
    if(btn.key == MenuKey) {
        setExpanded(!m_expanded);
        return;
    }
    if(btn.key == "Details"_L1) {
        m_theme->setDetailsShown(!m_theme->detailsShown()); // Buttons.topDetails()
        return;
    }
    if(btn.key == "Library"_L1) {
        m_theme->toggleSidePanel(GeorgiaTheme::SidePanel::Library);
        return;
    }
    if(btn.key == "Biography"_L1) {
        m_theme->toggleSidePanel(GeorgiaTheme::SidePanel::Biography);
        return;
    }
    // Compact layout: this button is labelled "Playlist" and opens the Up Next page as a full page.
    // Pressing it again returns to the album art, like the other panel buttons.
    if(btn.key == PlaylistKey) {
        m_theme->setPlaylistShown(!m_theme->playlistShown());
        return;
    }
    if(btn.key == "Rating"_L1) {
        openRatingMenu(mapToGlobal(QPoint{static_cast<int>(btn.rect.left()), static_cast<int>(btn.rect.bottom())}));
        return;
    }
    if(btn.key == "Lyrics"_L1) {
        m_theme->setLyricsShown(!m_theme->lyricsShown()); // Buttons.topLyrics()
        return;
    }
    if(!isMenuButton(btn.key)) {
        // Library/Biography/Rating panels are not ported yet.
        return;
    }

    QMenu* menu{nullptr};
    if(btn.key == OptionsKey) {
        menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);

        // Georgia: Theme / Style / Brightness (gr-menu.js themeOptions, styleOptions, displayOptions)
        QMenu* themeMenu = menu->addMenu(tr("Theme"));
        auto* themeGroup = new QActionGroup(themeMenu);
        const QString theme = m_theme->themeKey();
        for(int i{0}; i < GeorgiaTheme::themeKeys().size(); ++i) {
            const QString key = GeorgiaTheme::themeKeys().at(i);
            auto* action      = themeMenu->addAction(GeorgiaTheme::themeNames().at(i));
            action->setCheckable(true);
            action->setChecked(key == theme);
            themeGroup->addAction(action);
            QObject::connect(action, &QAction::triggered, this, [this, key]() { m_theme->setThemeKey(key); });
            if(i == 3 || i == 7) {
                themeMenu->addSeparator();
            }
        }

        QMenu* styleMenu = menu->addMenu(tr("Style"));
        auto* styleGroup = new QActionGroup(styleMenu);
        const QString style = m_theme->styleKey();
        auto* defaultStyle  = styleMenu->addAction(tr("Default"));
        defaultStyle->setCheckable(true);
        defaultStyle->setChecked(style.isEmpty());
        styleGroup->addAction(defaultStyle);
        QObject::connect(defaultStyle, &QAction::triggered, this, [this]() { m_theme->setStyleKey({}); });
        styleMenu->addSeparator();
        if(theme == "reborn"_L1 || theme == "random"_L1) {
            auto* night = styleMenu->addAction(tr("Night"));
            night->setCheckable(true);
            night->setChecked(m_theme->nightStyle());
            QObject::connect(night, &QAction::toggled, this, [this](bool on) { m_theme->setNightStyle(on); });
            styleMenu->addSeparator();
        }
        for(int i{0}; i < GeorgiaTheme::styleKeys().size(); ++i) {
            const QString key = GeorgiaTheme::styleKeys().at(i);
            // theme specific styles, as in Georgia's menu
            const bool rebornOnly = key.startsWith("styleReborn"_L1) || key == "styleBlackReborn"_L1
                                 || key == "styleBlackAndWhiteReborn"_L1;
            if((rebornOnly && theme != "reborn"_L1) || (key.startsWith("styleRandom"_L1) && theme != "random"_L1)) {
                continue;
            }
            if(key == "styleBlackAndWhite"_L1 || key == "styleBlackReborn"_L1 || key == "styleRandomPastel"_L1) {
                styleMenu->addSeparator();
            }
            auto* action = styleMenu->addAction(GeorgiaTheme::styleNames().at(i));
            action->setCheckable(true);
            action->setChecked(key == style);
            styleGroup->addAction(action);
            QObject::connect(action, &QAction::triggered, this, [this, key]() { m_theme->setStyleKey(key); });
        }

        QMenu* brightnessMenu = menu->addMenu(tr("Brightness"));
        auto* brightnessGroup = new QActionGroup(brightnessMenu);
        for(const int percent : {-50, -40, -30, -25, -20, -15, -10, -5, 0, 5, 10, 15, 20, 25, 30, 40, 50}) {
            auto* action = brightnessMenu->addAction(percent == 0 ? tr("Default") : u"%1%2%"_s.arg(percent > 0 ? u"+"_s : u""_s).arg(percent));
            action->setCheckable(true);
            action->setChecked(percent == m_theme->themeBrightness());
            brightnessGroup->addAction(action);
            QObject::connect(action, &QAction::triggered, this, [this, percent]() { m_theme->setThemeBrightness(percent); });
            if(percent == -5 || percent == 0) {
                brightnessMenu->addSeparator();
            }
        }
        menu->addSeparator();

        // Compact layout: the reference design. Turning it off restores Georgia's wide layout.
        auto* compactMode = menu->addAction(tr("Compact mode (narrow window)"));
        compactMode->setCheckable(true);
        compactMode->setChecked(m_theme->compactMode());
        QObject::connect(compactMode, &QAction::toggled, this,
                         [this](bool checked) { m_theme->setCompactMode(checked); });
        menu->addSeparator();

        auto* hideTitle = menu->addAction(tr("Hide window title bar (after restart)"));
        hideTitle->setCheckable(true);
        hideTitle->setChecked(m_hideTitleBar);
        QObject::connect(hideTitle, &QAction::toggled, this, [this](bool checked) {
            m_hideTitleBar = checked;
            m_theme->settings()->fileSet(QString::fromLatin1(HideTitleBarKey), checked);
        });
        auto* spin = menu->addAction(tr("Spin disc art (Details)"));
        spin->setCheckable(true);
        spin->setChecked(m_theme->spinDiscArt());
        QObject::connect(spin, &QAction::toggled, this, [this](bool checked) { m_theme->setSpinDiscArt(checked); });
        menu->addSeparator();
        auto* lyricsGroup = new QActionGroup(menu);
        auto* fullLyrics  = menu->addAction(tr("Lyrics: full panel"));
        auto* overArt     = menu->addAction(tr("Lyrics: over album art"));
        for(auto* action : {fullLyrics, overArt}) {
            action->setCheckable(true);
            lyricsGroup->addAction(action);
        }
        (m_theme->lyricsFullLayout() ? fullLyrics : overArt)->setChecked(true);
        QObject::connect(fullLyrics, &QAction::triggered, this, [this]() { m_theme->setLyricsFullLayout(true); });
        QObject::connect(overArt, &QAction::triggered, this, [this]() { m_theme->setLyricsFullLayout(false); });
        auto* lyricsStyleGroup = new QActionGroup(menu);
        auto* modern           = menu->addAction(tr("Lyrics style: modern"));
        auto* classic    = menu->addAction(tr("Lyrics style: Georgia classic"));
        for(auto* action : {modern, classic}) {
            action->setCheckable(true);
            lyricsStyleGroup->addAction(action);
        }
        (m_theme->lyricsModern() ? modern : classic)->setChecked(true);
        QObject::connect(modern, &QAction::triggered, this, [this]() { m_theme->setLyricsModern(true); });
        QObject::connect(classic, &QAction::triggered, this, [this]() { m_theme->setLyricsModern(false); });
        auto* online = menu->addAction(tr("Search missing lyrics online (LRCLIB)"));
        online->setCheckable(true);
        online->setChecked(m_theme->lyricsOnline());
        QObject::connect(online, &QAction::toggled, this, [this](bool checked) { m_theme->setLyricsOnline(checked); });
        auto* bioOnline = menu->addAction(tr("Fetch biographies from Wikipedia"));
        bioOnline->setCheckable(true);
        bioOnline->setChecked(m_theme->settings()->fileValue(u"Georgia/BiographyOnline"_s, true).toBool());
        QObject::connect(bioOnline, &QAction::toggled, this,
                         [this](bool checked) { m_theme->settings()->fileSet(u"Georgia/BiographyOnline"_s, checked); });

        // The panel already has its own Library button, so the system Library menu is not shown as a
        // top-level entry of the expanded Menu (two "Library" labels side by side). Its actions
        // stay reachable here: scanning, searching and the library settings page.
        if(auto* libraryContainer = m_actionManager->actionContainer(Constants::Menus::Library)) {
            if(QMenu* systemMenu = libraryContainer->menu(); systemMenu && !systemMenu->actions().isEmpty()) {
                QMenu* libraryMenu = menu->addMenu(tr("Library tools"));
                libraryMenu->addActions(systemMenu->actions());
            }
        }
    }
    else if(auto* container = m_actionManager->actionContainer(Id{btn.key.mid(5).toLatin1().constData()})) {
        menu = container->menu();
    }
    if(!menu) {
        return;
    }
    m_collapseTimer.stop();
    const QRectF r = btn.rect;
    menu->popup(mapToGlobal(QPoint{static_cast<int>(r.left()), static_cast<int>(r.bottom())}));
}

// Buttons.topRating: rate the selected tracks, or the playing one
void TopMenuWidget::openRatingMenu(const QPoint& globalPos)
{
    TrackList tracks = m_selection ? m_selection->selectedTracks() : TrackList{};
    if(tracks.empty() && m_theme->isPlaying()) {
        tracks.push_back(m_theme->player()->currentTrack());
    }
    std::erase_if(tracks, [](const Track& t) { return !t.isValid(); });
    if(tracks.empty() || !m_library) {
        return;
    }

    const int current = static_cast<int>(std::round(tracks.front().rating() * 5));
    auto* menu        = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    auto* group = new QActionGroup(menu);
    const QStringList labels{tr("No rating"), tr("1 Star"), tr("2 Stars"), tr("3 Stars"), tr("4 Stars"), tr("5 Stars")};
    for(int stars{0}; stars < labels.size(); ++stars) {
        auto* action = menu->addAction(labels[stars]);
        action->setCheckable(true);
        action->setChecked(stars == current);
        group->addAction(action);
        QObject::connect(action, &QAction::triggered, this, [this, tracks, stars]() {
            TrackList rated = tracks;
            for(Track& t : rated) {
                t.setRating(static_cast<float>(stars) / 5.0F);
            }
            m_library->updateTrackStats(rated, Track::Stat::Rating);
        });
    }
    menu->popup(globalPos);
}

void TopMenuWidget::mouseMoveEvent(QMouseEvent* event)
{
    const int hovered = buttonAt(event->position());
    if(m_pressed < 0) {
        setButtonState(hovered, hovered >= 0 ? 1 : 0);
    }
    setCursor(hovered >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    FyWidget::mouseMoveEvent(event);
}

void TopMenuWidget::mousePressEvent(QMouseEvent* event)
{
    if(event->button() == Qt::LeftButton && m_framelessApplied && buttonAt(event->position()) < 0
       && !edgesAt(event->globalPosition().toPoint())) {
        if(QWindow* handle = window()->windowHandle()) {
            handle->startSystemMove();
            return;
        }
    }
    // right-click on Library: Library Explorer for the playing artist / album
    if(event->button() == Qt::RightButton) {
        if(const int btn = buttonAt(event->position()); btn >= 0 && m_buttons[btn].key == "Library"_L1) {
            auto* menu = new QMenu(this);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            const bool playing = m_theme->track().isValid();
            auto* artist       = menu->addAction(tr("Library Explorer: playing artist"));
            auto* album        = menu->addAction(tr("Library Explorer: playing album"));
            artist->setEnabled(playing);
            album->setEnabled(playing);
            QObject::connect(artist, &QAction::triggered, this, [this]() { emit m_theme->explorerNowPlayingRequested(false); });
            QObject::connect(album, &QAction::triggered, this, [this]() { emit m_theme->explorerNowPlayingRequested(true); });
            menu->popup(mapToGlobal(QPoint{static_cast<int>(m_buttons[btn].rect.left()),
                                           static_cast<int>(m_buttons[btn].rect.bottom())}));
            return;
        }
    }
    if(event->button() == Qt::LeftButton) {
        if(const int btn = buttonAt(event->position()); btn >= 0) {
            m_pressed = btn;
            setButtonState(btn, 2);
            if(m_buttons[btn].key == MenuKey || isMenuButton(m_buttons[btn].key)) {
                // Menus open on press, like foobar2000's menu buttons
                m_pressed = -1;
                openMenu(btn);
                setButtonState(-1, 0);
            }
            return;
        }
    }
    FyWidget::mousePressEvent(event);
}

void TopMenuWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if(event->button() == Qt::LeftButton && m_pressed >= 0) {
        const int pressed = m_pressed;
        m_pressed         = -1;
        const int over    = buttonAt(event->position());
        setButtonState(over, over >= 0 ? 1 : 0);
        if(over == pressed) {
            openMenu(pressed);
        }
        return;
    }
    FyWidget::mouseReleaseEvent(event);
}

void TopMenuWidget::leaveEvent(QEvent* event)
{
    if(m_pressed < 0) {
        setButtonState(-1, 0);
    }
    FyWidget::leaveEvent(event);
}
} // namespace Fooyin::Georgia
