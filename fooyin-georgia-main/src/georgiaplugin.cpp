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

#include <core/plugins/coreplugincontext.h>
#include <gui/layout/layoutprovider.h>
#include <gui/plugins/guiplugincontext.h>
#include <gui/widgetprovider.h>
#include <utils/settings/settingsmanager.h>

#include <QApplication>
#include <QDir>
#include <QMainWindow>
#include <utils/fypaths.h>

#include <QSettings>
#include <QTimer>
#include <QFile>
#include <QEvent>
#include <QSplitter>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#endif

using namespace Qt::StringLiterals;

namespace {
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
    const QString vertical = splitterState(Qt::Vertical, {40, 1000, 120});
    const QString layout
        = uR"json({"Name":"Georgia","Widgets":[{"SplitterVertical":{"Locked":[true,false,true],"State":"%1","Widgets":[
            {"GeorgiaTopMenu":{}},{"GeorgiaMain":{}},{"GeorgiaLowerBar":{}}]}}]})json"_s.arg(vertical);

    // fooyin keeps a saved copy of a layout once it has been selected, and that copy wins over the one
    // registered here. Replace copies saved by older versions of this plugin (before GeorgiaMain).
    const QString saved = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                        + u"/fooyin/layouts/Georgia.fyl"_s;
    if(QFile file{saved}; file.open(QIODevice::ReadOnly)) {
        const QByteArray content = file.readAll();
        file.close();
        if(content.contains("GeorgiaArtwork") && !content.contains("GeorgiaMain")) {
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
}
} // namespace Fooyin::Georgia

#include "moc_georgiaplugin.cpp"
