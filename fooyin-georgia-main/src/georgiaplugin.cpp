#include "georgiaplugin.h"

#include "artworkwidget.h"
#include "biographywidget.h"
#include "detailswidget.h"
#include "explorerwidget.h"
#include "georgiatheme.h"
#include "librarywidget.h"
#include "lowerbarwidget.h"
#include "mainpanelwidget.h"
#include "playlistwidget.h"
#include "topmenuwidget.h"
#include "upnextwidget.h"

#include <core/plugins/coreplugincontext.h>
#include <gui/layout/layoutprovider.h>
#include <gui/plugins/guiplugincontext.h>
#include <gui/widgetprovider.h>
#include <utils/settings/settingsmanager.h>

#include <QApplication>
#include <QByteArray>
#include <QDir>
#include <QGuiApplication>
#include <QMainWindow>
#include <utils/fypaths.h>

#include <QSettings>
#include <QTimer>
#include <QFile>
#include <QEvent>
#include <QObject>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QSplitter>
#include <QStandardPaths>
#include <QWidget>

#include <algorithm>
#include <cmath>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#endif

using namespace Qt::StringLiterals;

namespace {
// Compact layout: the portrait window size of the reference design (3:4).
constexpr int CompactWindowWidth  = 720;
constexpr int CompactWindowHeight = 960;
constexpr int CompactMinWidth     = 480;
constexpr int CompactMinHeight    = 640;
// The default size is only reduced when the screen is too short to show it with a little room.
constexpr int CompactWindowMargin = 40;
#ifdef Q_OS_WIN
// Windows 11: ask DWM to round the corners of the frameless main window (ignored on Windows 10).
class RoundedCornersFilter : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if(event->type() == QEvent::Show) {
            if(auto* widget = qobject_cast<QWidget*>(watched); widget && widget->isWindow()) {
                const auto hwnd              = reinterpret_cast<HWND>(widget->winId());
                const DWORD cornerPreference = 2; // DWMWCP_ROUND
                DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &cornerPreference,
                                      sizeof(cornerPreference));
            }
        }
        return QObject::eventFilter(watched, event);
    }
};
#endif

QString splitterState(Qt::Orientation orientation, const QList<int>& sizes)
{
    QSplitter splitter{orientation};
    for(qsizetype i{0}; i < sizes.size(); ++i) {
        splitter.addWidget(new QWidget(&splitter));
    }
    splitter.setSizes(sizes);
    splitter.setHandleWidth(0); // Georgia panels touch each other
    splitter.setChildrenCollapsible(false);
    return QString::fromLatin1(splitter.saveState().toBase64());
}

// Compact mode: fooyin restores the geometry the user last had, so the compact size is applied again
// on every start, after the window has been shown (that is when the restored geometry is in place).
// The default size is portrait (3:4); on a screen too short to hold it the window shrinks
// proportionally. The position is kept, but pushed back on screen if the restored one would leave part
// of the window outside the available area. A size picked by hand during a session still applies until
// the player is closed.
class CompactWindowFilter : public QObject
{
public:
    CompactWindowFilter(Fooyin::Georgia::GeorgiaTheme* theme, QWidget* window)
        : QObject{window}
        , m_theme{theme}
        , m_window{window}
    {
        window->installEventFilter(this);
        QObject::connect(m_theme, &Fooyin::Georgia::GeorgiaTheme::compactModeChanged, this, [this]() {
            // The compact layout needs a portrait window; the minimum size stops it from being dragged
            // narrow enough to clip the lower bar. Turning compact mode off releases it again.
            if(m_theme->compactMode()) {
                m_applied = true;
                applyCompactSize();
            }
            else {
                m_window->setMinimumSize(0, 0);
            }
        });
    }

    static void install(Fooyin::Georgia::GeorgiaTheme* theme, QWidget* window)
    {
        // The window is not shown yet, so the actual resize waits for QEvent::Show: that is when the
        // geometry restored by fooyin is in place.
        new CompactWindowFilter(theme, window);
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if(event->type() == QEvent::Show && !m_applied && m_theme->compactMode()) {
            // The window manager restores the saved geometry as part of the show, so resize once the
            // event loop is back in control. Only the first show of a session counts: a size the user
            // picks afterwards is left alone until the next start.
            m_applied = true;
            QTimer::singleShot(0, m_window, [this]() { applyCompactSize(); });
        }
        return QObject::eventFilter(watched, event);
    }

private:
    void applyCompactSize()
    {
        if(m_window->isMinimized() || m_window->isFullScreen() || m_window->isMaximized()) {
            m_window->showNormal();
        }

        double height = CompactWindowHeight;
        double width  = CompactWindowWidth;

        const QScreen* scr = m_window->screen();
        if(!scr) {
            scr = QGuiApplication::primaryScreen();
        }
        const QRect available = scr ? scr->availableGeometry() : QRect{};
        if(scr && available.height() < CompactWindowHeight + CompactWindowMargin) {
            // Too short a screen: shrink proportionally, keeping the 3:4 portrait ratio.
            height = std::floor(available.height() * 0.92);
            width  = std::round(height * 3.0 / 4.0);
        }

        // The reference minimum, but never more than the size actually applied: on a screen too short
        // even for the minimum, a larger minimum would push the window off the screen again.
        const QSize minSize{std::min<int>(CompactMinWidth, static_cast<int>(width)),
                            std::min<int>(CompactMinHeight, static_cast<int>(height))};
        m_window->setMinimumSize(minSize);
        m_window->resize(static_cast<int>(width), static_cast<int>(height));

        if(scr) {
            // Keep the window fully inside the available area, moving it only as far as needed.
            const QRect frame = m_window->frameGeometry();
            int x             = frame.x();
            int y             = frame.y();
            if(x + frame.width() > available.right() + 1) {
                x = available.right() + 1 - frame.width();
            }
            if(y + frame.height() > available.bottom() + 1) {
                y = available.bottom() + 1 - frame.height();
            }
            x = std::max(x, available.left());
            y = std::max(y, available.top());
            if(x != frame.x() || y != frame.y()) {
                m_window->move(x, y);
            }
        }
    }

    Fooyin::Georgia::GeorgiaTheme* m_theme;
    QWidget* m_window;
    //! the compact size is applied once per session, on the first show of the window
    bool m_applied{false};
};
} // namespace
namespace Fooyin::Georgia {
void GeorgiaPlugin::initialise(const CorePluginContext& context)
{
    m_playerController = context.playerController;
    m_settings         = context.settingsManager;
    m_playlistHandler  = context.playlistHandler;
    m_library          = context.library;
}

void GeorgiaPlugin::initialise(const GuiPluginContext& context)
{
    m_theme = new GeorgiaTheme(m_playerController, context.coverRepository, m_settings, this);
    m_theme->setPlaylistHandler(m_playlistHandler);
#ifdef GEORGIA_DEV_HOOKS // headless test hooks (cmake -DGEORGIA_DEV_HOOKS=ON)
    if(qEnvironmentVariableIsSet("GEORGIA_SNAPSHOT_DETAILS")) { // development aid for headless checks
        m_theme->setDetailsShown(true);
    }
    if(const QString side = qEnvironmentVariable("GEORGIA_SNAPSHOT_SIDE"); !side.isEmpty()) {
        m_theme->toggleSidePanel(side == "library"_L1 ? GeorgiaTheme::SidePanel::Library : GeorgiaTheme::SidePanel::Biography);
    }
    if(qEnvironmentVariableIsSet("GEORGIA_SNAPSHOT_LYRICS")) {
        m_theme->setLyricsShown(true);
    }
    if(const QString ex = qEnvironmentVariable("GEORGIA_SNAPSHOT_EXPLORER"); !ex.isEmpty()) {
        QTimer::singleShot(3000, m_theme, [this, ex]() { emit m_theme->explorerNowPlayingRequested(ex == "album"_L1); });
    }
#endif

    auto* provider = context.widgetProvider;
    provider->registerWidget(u"GeorgiaArtwork"_s, [this]() { return new ArtworkWidget(m_theme); },
                             tr("Georgia Album Art"));
    provider->setSubMenus(u"GeorgiaArtwork"_s, {u"Georgia"_s});
    provider->registerWidget(
        u"GeorgiaPlaylist"_s,
        [this, ctx = context]() {
            return new PlaylistWidget(m_theme, m_playlistHandler, ctx.playlistSelection, ctx.trackSelection,
                                      ctx.coverRepository, ctx.playlistInteractor);
        },
        tr("Georgia Playlist"));
    provider->setSubMenus(u"GeorgiaPlaylist"_s, {u"Georgia"_s});
    provider->registerWidget(
        u"GeorgiaMain"_s,
        [this, ctx = context, provider]() {
            auto* library = new LibraryWidget(m_theme, m_library, ctx.trackSelection, ctx.coverRepository);
            auto* main    = new MainPanelWidget(m_theme, new ArtworkWidget(m_theme),
                                                    new PlaylistWidget(m_theme, m_playlistHandler, ctx.playlistSelection,
                                                                       ctx.trackSelection, ctx.coverRepository,
                                                                       ctx.playlistInteractor),
                                                    new UpNextWidget(m_theme, m_playlistHandler, ctx.coverRepository),
                                                    new DetailsWidget(m_theme), new BiographyWidget(m_theme), library);
            main->setExplorer(new ExplorerWidget(m_theme, m_library, ctx.trackSelection, ctx.coverRepository));
            return main;
        },
        tr("Georgia Main (album art + playlist)"));
    provider->setSubMenus(u"GeorgiaMain"_s, {u"Georgia"_s});
    provider->registerWidget(u"GeorgiaTopMenu"_s,
                             [this, actions = context.actionManager, selection = context.trackSelection]() {
                                 return new TopMenuWidget(m_theme, actions, selection, m_library);
                             },
                             tr("Georgia Top Menu"));
    provider->setSubMenus(u"GeorgiaTopMenu"_s, {u"Georgia"_s});
    provider->registerWidget(u"GeorgiaLowerBar"_s, [this]() { return new LowerBarWidget(m_theme); },
                             tr("Georgia Lower Bar"));
    provider->setSubMenus(u"GeorgiaLowerBar"_s, {u"Georgia"_s});

    // Georgia-ReBORN Default layout: top menu, album art | playlist, lower bar.
    // The compact lower bar is taller (186 instead of 120), so the splitter sizes differ too.
    const bool compact     = m_theme->compactMode();
    const int lowerBarSize = compact ? static_cast<int>(LowerBarWidget::CompactHeight) : 120;
    const QString vertical = splitterState(Qt::Vertical, {40, 1000, lowerBarSize});
    const QString layout
        = uR"json({"Name":"Georgia","Widgets":[{"SplitterVertical":{"Locked":[true,false,true],"State":"%1","Widgets":[
            {"GeorgiaTopMenu":{}},{"GeorgiaMain":{}},{"GeorgiaLowerBar":{"CompactLayout":%2}}]}}]})json"_s
              .arg(vertical)
              .arg(LowerBarWidget::CompactLayoutVersion);

    // fooyin keeps a saved copy of a layout once it has been selected, and that copy wins over the one
    // registered here. Replace copies saved by older versions of this plugin (before GeorgiaMain, or
    // before the compact lower bar). The marker carries a version, so a saved copy written before the
    // bar was resized is replaced too: it still holds the old splitter height.
    const QString saved = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                        + u"/fooyin/layouts/Georgia.fyl"_s;
    if(QFile file{saved}; file.open(QIODevice::ReadOnly)) {
        const QByteArray content = file.readAll();
        file.close();
        const bool preGeorgiaMain = content.contains("GeorgiaArtwork") && !content.contains("GeorgiaMain");
        // The saved JSON is written by fooyin, so the spacing around the colon is not ours to assume:
        // find the marker and read the number that follows it.
        const int marker = content.indexOf(LowerBarWidget::CompactLayoutKey);
        int savedVersion = -1;
        if(marker >= 0) {
            const int colon = content.indexOf(':', marker);
            if(colon >= 0) {
                savedVersion = content.mid(colon + 1).trimmed().toInt();
            }
        }
        if(preGeorgiaMain || (compact && savedVersion != LowerBarWidget::CompactLayoutVersion)) {
            QFile::remove(saved);
        }
    }

    context.layoutProvider->registerLayout(layout.toUtf8());

    // Georgia hides the window title bar. Window flags must be set before the main window is first
    // shown; changing them later recreates the surface and Wayland drops the connection.
    const QSettings state{Utils::statePath(u"fooyin.state"_s), QSettings::IniFormat};
    const bool georgiaActive = state.value(u"Interface/ActiveLayout"_s).toString() == "Georgia"_L1;
    const bool hideTitleBar
        = m_settings->fileValue(QString::fromLatin1(TopMenuWidget::HideTitleBarKey), true).toBool();
    if(georgiaActive && hideTitleBar) {
        for(QWidget* widget : QApplication::topLevelWidgets()) {
            if(auto* mainWindow = qobject_cast<QMainWindow*>(widget); mainWindow && !mainWindow->isVisible()) {
                mainWindow->setWindowFlag(Qt::FramelessWindowHint, true);
#ifdef Q_OS_WIN
                mainWindow->installEventFilter(new RoundedCornersFilter(mainWindow));
#endif
            }
        }
    }

    // Compact layout: the reference is a narrow, tall portrait window. fooyin restores the geometry
    // the user last had, so the compact size is applied again on every start; a size picked by hand
    // during a session still applies until the player is closed. The filter is installed even when
    // compact mode is off, so turning it on later resizes the window and sets the minimum size.
    if(georgiaActive) {
        for(QWidget* widget : QApplication::topLevelWidgets()) {
            if(auto* mainWindow = qobject_cast<QMainWindow*>(widget); mainWindow && !mainWindow->isVisible()) {
                CompactWindowFilter::install(m_theme, mainWindow);
            }
        }
    }
}
} // namespace Fooyin::Georgia

#include "moc_georgiaplugin.cpp"
