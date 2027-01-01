#include "mainpanelwidget.h"

#include "explorerwidget.h"

#include "artworkwidget.h"
#include "biographywidget.h"
#include "detailswidget.h"
#include "georgiatheme.h"
#include "librarywidget.h"
#include "lyricswidget.h"
#include "playlistwidget.h"
#include "upnextwidget.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonObject>
#include <QStandardPaths>
#include <QPainter>
#include <QRect>
#include <QVariantAnimation>
#include <QTimer>

#include <core/player/playercontroller.h>

using namespace Qt::StringLiterals;

namespace {
// Snapshot of the previous view that fades out over the new one
class FadeOverlay : public QWidget
{
public:
    FadeOverlay(const QPixmap& snapshot, QWidget* parent)
        : QWidget{parent}
        , m_snapshot{snapshot}
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(parent->rect());
        auto* anim = new QVariantAnimation(this);
        anim->setDuration(250);
        anim->setStartValue(1.0);
        anim->setEndValue(0.0);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            m_opacity = v.toDouble();
            update();
        });
        QObject::connect(anim, &QVariantAnimation::finished, this, &QObject::deleteLater);
        raise();
        show();
        anim->start();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter p{this};
        p.setOpacity(m_opacity);
        p.drawPixmap(0, 0, m_snapshot);
    }

private:
    QPixmap m_snapshot;
    double m_opacity{1.0};
};
} // namespace

namespace Fooyin::Georgia {
MainPanelWidget::MainPanelWidget(GeorgiaTheme* theme, ArtworkWidget* artwork, PlaylistWidget* playlist,
                                 UpNextWidget* upNext, DetailsWidget* details, BiographyWidget* biography,
                                 FyWidget* library, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
    , m_details{details}
    , m_artwork{artwork}
    , m_playlist{playlist}
    , m_upNext{upNext}
    , m_lyrics{new LyricsWidget(theme, this)}
    , m_biography{biography}
    , m_library{library}
{
    m_biography->setParent(this);
    m_upNext->setParent(this);
    if(m_library) {
        m_library->setParent(this); // GeorgiaLibrary draws itself with the Georgia palette
    }
    m_artwork->setParent(this);
    m_playlist->setParent(this);
    m_details->setParent(this);
    setMinimumSize(400, 200);
    QObject::connect(m_theme, &GeorgiaTheme::panelChanged, this, &MainPanelWidget::updatePanels);
    // 6в: the compact lower bar's artist line and track title switch the view to Library (the theme
    // does that and emits panelChanged first), then ask the library panel to reveal the node there.
    // m_library is kept as FyWidget*, so the widget is cast once here rather than at every call.
    if(auto* libraryWidget = qobject_cast<LibraryWidget*>(m_library)) {
        QObject::connect(m_theme, &GeorgiaTheme::libraryArtistRequested, libraryWidget, &LibraryWidget::revealArtist);
        QObject::connect(m_theme, &GeorgiaTheme::libraryAlbumRequested, libraryWidget, &LibraryWidget::revealAlbum);
    }
    // toggling compact mode moves the album art between the half and the whole panel
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, [this]() {
        const int half = width() / 2;
        m_artwork->setGeometry(m_theme->compactMode() ? rect() : QRect{0, 0, half, height()});
        updatePanels();
    });
    // the art rect changes after the art widgets have processed a new cover
    const auto deferPlace = [this]() { QTimer::singleShot(0, this, &MainPanelWidget::placeLyrics); };
    QObject::connect(m_theme, &GeorgiaTheme::coverChanged, this, deferPlace);
    QObject::connect(m_theme->player(), &PlayerController::playStateChanged, this, deferPlace);
    updatePanels();

#ifdef GEORGIA_DEV_HOOKS // headless test hooks (cmake -DGEORGIA_DEV_HOOKS=ON)
    if(const QString out = qEnvironmentVariable("GEORGIA_TEST_FADE"); !out.isEmpty()) { // development aid
        QTimer::singleShot(4000, this, [this, out]() {
            m_theme->setDetailsShown(!m_theme->detailsShown());
            QTimer::singleShot(100, this, [this, out]() { window()->grab().save(out); });
        });
    }
#endif
}

// Library Explorer: a full panel page over everything else, opened from the library or the top menu
void MainPanelWidget::setExplorer(ExplorerWidget* explorer)
{
    m_explorer = explorer;
    m_explorer->setParent(this);
    m_explorer->setGeometry(rect());
    m_explorer->hide();
    const auto open = [this](const auto& load) {
        QPixmap before;
        if(isVisible() && !m_explorer->isVisible()) {
            before = grab();
        }
        load();
        m_explorer->setGeometry(rect());
        if(!before.isNull()) {
            new FadeOverlay(before, this);
        }
    };
    QObject::connect(m_theme, &GeorgiaTheme::explorerArtistRequested, this,
                     [this, open](const QString& artist) { open([&]() { m_explorer->showArtist(artist); }); });
    QObject::connect(m_theme, &GeorgiaTheme::explorerAlbumRequested, this,
                     [this, open](const Track& track) { open([&]() { m_explorer->showAlbum(track); }); });
    QObject::connect(m_theme, &GeorgiaTheme::explorerNowPlayingRequested, this,
                     [this, open](bool album) { open([&]() { m_explorer->showNowPlaying(album); }); });
    QObject::connect(m_explorer, &ExplorerWidget::closeRequested, this, [this]() {
        const QPixmap before = grab();
        m_explorer->hide();
        new FadeOverlay(before, this);
    });
}

// Details replaces the album art + playlist view (Buttons.topDetails)
void MainPanelWidget::updatePanels()
{
    // switching panels leaves the Library Explorer
    if(m_explorer && m_explorer->isVisible()) {
        m_explorer->hide();
    }
    // Compact layout: the album art fills the window, so the playlist has no place beside it.
    // Library, Biography, Lyrics and Details still work: they replace the art, as before.
    const bool compact       = m_theme->compactMode();
    // crossfade from the current view (only when something visibly changes)
    const bool lyricsVisible = m_theme->lyricsShown() && m_theme->isPlaying();
    const auto side          = m_theme->sidePanel();
    const bool details       = m_theme->detailsShown();
    // Compact layout: the top menu's "Playlist" button (labelled Up Next there) opens the Up Next page
    // as a full page; the playlist widget itself stays hidden (the album art fills the window). The
    // wide layout keeps the playlist beside the art, as before.
    const bool playlistPage = compact && m_theme->playlistShown() && !details;
    const bool showPlaylist = !compact && !details && side == GeorgiaTheme::SidePanel::Playlist;
    const bool showLibrary  = !details && side == GeorgiaTheme::SidePanel::Library && m_library;
    const bool showBio      = !details && side == GeorgiaTheme::SidePanel::Biography;
    const bool changing     = m_details->isVisible() != details || m_lyrics->isVisible() != lyricsVisible
                       || m_playlist->isVisible() != showPlaylist || m_upNext->isVisible() != playlistPage
                       || m_biography->isVisible() != showBio
                       || (m_library && m_library->isVisible() != showLibrary);
    QPixmap before;
    if(isVisible() && changing && width() > 0 && height() > 0) {
        before = grab();
    }

    // In the compact layout the library takes the whole window (there is no art beside it).
    const bool fullLibrary = showLibrary && (compact || m_theme->libraryFullLayout());
    const int half         = width() / 2;
    m_details->setVisible(details);
    m_artwork->setVisible(!details && !fullLibrary && !playlistPage);
    if(m_library) {
        m_library->setGeometry(fullLibrary ? rect() : QRect{half, 0, width() - half, height()});
    }
    m_playlist->setVisible(showPlaylist);
    m_playlist->setGeometry(QRect{half, 0, width() - half, height()});
    // the compact Up Next page fills the panel
    m_upNext->setVisible(playlistPage);
    m_upNext->setGeometry(rect());
    m_biography->setVisible(showBio);
    if(m_library) {
        m_library->setVisible(showLibrary);
    }
    placeLyrics();
    if(!before.isNull()) {
        new FadeOverlay(before, this); // on top of everything, including the lyrics
    }
}

// Library panel: fooyin's tree in Georgia's playlist colours and fonts
void MainPanelWidget::styleLibrary()
{
    const Palette& pal = m_theme->palette();
    QPalette qp        = m_library->palette();
    for(const auto group : {QPalette::Active, QPalette::Inactive}) {
        qp.setColor(group, QPalette::Window, pal.p(u"bg"_s));
        qp.setColor(group, QPalette::Base, pal.p(u"bg"_s));
        qp.setColor(group, QPalette::AlternateBase, pal.p(u"row_stripes_bg"_s, pal.p(u"bg"_s)));
        qp.setColor(group, QPalette::Text, pal.p(u"row_title_normal"_s));
        qp.setColor(group, QPalette::WindowText, pal.p(u"row_title_normal"_s));
        qp.setColor(group, QPalette::ButtonText, pal.p(u"row_title_normal"_s));
        qp.setColor(group, QPalette::Highlight, pal.p(u"row_nowplaying_bg"_s));
        qp.setColor(group, QPalette::HighlightedText, pal.p(u"row_title_playing"_s));
        qp.setColor(group, QPalette::Button, pal.p(u"bg"_s));
        qp.setColor(group, QPalette::Mid, pal.p(u"header_line_normal"_s));
    }
    m_library->setPalette(qp);
    for(QWidget* child : m_library->findChildren<QWidget*>()) {
        child->setPalette(qp);
    }
    m_library->setAutoFillBackground(true);
    QFont font = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14));
    m_library->setFont(font);

    // fooyin's tree fills its viewport from the app style palette; with a background image it doesn't.
    // Give it a 1x1 image in Georgia's panel colour (stretched) as a custom background.
    const QColor bg       = pal.p(u"bg"_s);
    const QString dir     = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + u"/fooyin/georgia"_s;
    const QString bgImage = dir + u"/library-bg-"_s + bg.name(QColor::HexRgb).mid(1) + u".png"_s;
    if(!QFile::exists(bgImage)) {
        QDir{}.mkpath(dir);
        QImage img{1, 1, QImage::Format_RGB32};
        img.fill(bg);
        img.save(bgImage);
    }
    QJsonObject background;
    background["BackgroundImageMode"_L1]    = 2; // Custom
    background["BackgroundCustomImage"_L1]  = bgImage;
    background["BackgroundScaling"_L1]      = 1; // Scaled (stretch)
    background["BackgroundOpacity"_L1]      = 100;
    background["BackgroundBlur"_L1]         = 0;
    background["BackgroundFadeDuration"_L1] = 0;
    QJsonObject layout;
    layout["Background"_L1]       = background;
    layout["PlayingRowColour"_L1] = pal.p(u"row_title_playing"_s).name(QColor::HexArgb);
    m_library->loadLayoutData(layout);

    // fooyin's views take their base from the style, so set it explicitly
    const auto css = [](const QColor& c) { return c.name(QColor::HexArgb); };
    m_library->setStyleSheet(
        uR"(QAbstractItemView { background: %1; color: %2; border: none; selection-background-color: %3;
                               selection-color: %4; alternate-background-color: %5; }
            QAbstractItemView::item:hover { background: %5; }
            QHeaderView::section { background: %1; color: %6; border: none; border-bottom: 1px solid %7; padding: 4px; }
            QScrollBar:vertical { background: %1; width: 10px; }
            QScrollBar::handle:vertical { background: %7; min-height: 20px; }
            QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
            QLineEdit { background: %5; color: %2; border: 1px solid %7; })"_s.arg(
            css(pal.p(u"bg"_s)), css(pal.p(u"row_title_normal"_s)), css(pal.p(u"row_nowplaying_bg"_s)),
            css(pal.p(u"row_title_playing"_s)), css(pal.p(u"row_stripes_bg"_s, pal.p(u"bg"_s))),
            css(pal.p(u"header_artist_normal"_s)), css(pal.p(u"header_line_normal"_s))));
}

// lyricsLayout 'normal': lyrics cover the album art of the visible view
void MainPanelWidget::placeLyrics()
{
    const bool details = m_theme->detailsShown();
    const bool show    = m_theme->lyricsShown() && m_theme->isPlaying();
    if(!show) {
        m_lyrics->hide();
        return;
    }
    const bool full = m_theme->lyricsFullLayout();
    QRect area      = full ? rect() : (details ? m_details->artRect() : m_artwork->artRect());
    if(area.isEmpty()) {
        // no album art stub: the art panel area (the whole panel in the compact layout)
        area = details ? QRect{width() / 4, 0, width() / 2, height()}
                       : (m_theme->compactMode() ? rect() : QRect{0, 0, width() / 2, height()});
    }
    m_lyrics->setFullLayout(full);
    m_lyrics->setDetailsBackground(details && !full);
    m_lyrics->setGeometry(area);
    m_lyrics->raise();
    m_lyrics->show();
}

QString MainPanelWidget::name() const
{
    return u"Georgia Main"_s;
}

QString MainPanelWidget::layoutName() const
{
    return u"GeorgiaMain"_s;
}

void MainPanelWidget::saveLayoutData(QJsonObject& layout)
{
    QJsonObject playlist;
    m_playlist->saveLayoutData(playlist);
    layout["Playlist"_L1] = playlist;
}

void MainPanelWidget::loadLayoutData(const QJsonObject& layout)
{
    m_playlist->loadLayoutData(layout.value("Playlist"_L1).toObject());
}

void MainPanelWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    const int half    = width() / 2;
    const bool compact = m_theme->compactMode();
    // Compact layout: the album art takes the whole panel instead of the left half.
    m_artwork->setGeometry(compact ? rect() : QRect{0, 0, half, height()});
    // Compact layout: the Up Next page fills the panel instead of the playlist (it is shown by updatePanels)
    m_playlist->setGeometry(QRect{half, 0, width() - half, height()});
    m_upNext->setGeometry(rect());
    m_biography->setGeometry(half, 0, width() - half, height());
    if(m_explorer) {
        m_explorer->setGeometry(rect());
    }
    if(m_library) {
        const bool full = (compact || m_theme->libraryFullLayout()) && m_library->isVisible();
        m_library->setGeometry(full ? rect() : QRect{half, 0, width() - half, height()});
    }
    m_details->setGeometry(rect());
    QTimer::singleShot(0, this, &MainPanelWidget::placeLyrics);
}
} // namespace Fooyin::Georgia
