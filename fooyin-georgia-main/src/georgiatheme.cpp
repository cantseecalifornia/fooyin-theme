#include "georgiatheme.h"

#include "backdropwidget.h"

#include <core/player/playercontroller.h>
#include <core/playlist/playlisthandler.h>
#include <utils/settings/settingsmanager.h>
#include <gui/coverprovider.h>

#include <QCoreApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>
#include <QStandardPaths>
#include <QtConcurrent>

#include <algorithm>

Q_LOGGING_CATEGORY(GEORGIA, "fy.georgia")

using namespace Qt::StringLiterals;

namespace {
constexpr auto HelveticaFamily = "Helvetica Neue LT Pro";
constexpr auto SymbolsFamily   = "Reborn-Symbols";
} // namespace

namespace Fooyin::Georgia {
GeorgiaTheme::GeorgiaTheme(PlayerController* playerController, CoverRepository* coverRepository,
                           SettingsManager* settings, QObject* parent)
    : QObject{parent}
    , m_player{playerController}
    , m_settings{settings}
    , m_coverProvider{new CoverProvider(coverRepository, this)}
    , m_engine{std::make_unique<ColorEngine>()}
{
    m_coverProvider->setUsePlaceholder(false);
    loadFonts();

    // The backdrop owns the blur cache; every compact-layout panel paints its band of it.
    // No QObject parent: the unique_ptr owns it (a parent would delete it twice).
    m_backdrop = std::make_unique<Backdrop>(this);

    if(!m_engine->isValid()) {
        qCWarning(GEORGIA) << "Colour engine unavailable:" << m_engine->errorString();
    }

    QObject::connect(m_player, &PlayerController::currentTrackChanged, this, &GeorgiaTheme::handleTrackChanged);
    QObject::connect(m_player, &PlayerController::currentTrackUpdated, this, [this](const Track& track) {
        m_track = track;
        emit trackChanged();
    });
    QObject::connect(m_player, &PlayerController::playStateChanged, this,
                     [this](Player::PlayState state) { handlePlayState(state); });
    QObject::connect(m_coverProvider, &CoverProvider::coverAdded, this, [this](const Track& track) {
        if(track.id() == m_track.id()) {
            requestCover(m_track);
        }
    });
    // Blur the new cover once, then only re-stretch the cache on resize.
    QObject::connect(this, &GeorgiaTheme::coverChanged, this, [this]() { m_backdrop->refresh(); });

    m_playing = m_player->playState() != Player::PlayState::Stopped;
    recomputeColours();
    if(m_playing) {
        handleTrackChanged(m_player->currentTrack());
    }
}

GeorgiaTheme::~GeorgiaTheme() = default;

PlayerController* GeorgiaTheme::player() const
{
    return m_player;
}

void GeorgiaTheme::setPlaylistHandler(PlaylistHandler* handler)
{
    m_playlistHandler = handler;
}

QString GeorgiaTheme::playingPlaylistName() const
{
    if(!m_playlistHandler || !m_playing) {
        return {};
    }
    const PlaylistTrack current = m_player->currentPlaylistTrack();
    if(Playlist* pl = m_playlistHandler->playlistById(current.playlistId); pl && !pl->isTemporary()) {
        return pl->name();
    }
    return {};
}

SettingsManager* GeorgiaTheme::settings() const
{
    return m_settings;
}

const Palette& GeorgiaTheme::palette() const
{
    return m_palette;
}

const QPixmap& GeorgiaTheme::cover() const
{
    return m_cover;
}

const Track& GeorgiaTheme::track() const
{
    return m_track;
}

bool GeorgiaTheme::isPlaying() const
{
    return m_playing;
}

bool GeorgiaTheme::detailsShown() const
{
    return m_detailsShown;
}

bool GeorgiaTheme::spinDiscArt() const
{
    return m_settings->fileValue(u"Georgia/SpinDiscArt"_s, false).toBool();
}

void GeorgiaTheme::setSpinDiscArt(bool spin)
{
    if(spinDiscArt() != spin) {
        m_settings->fileSet(u"Georgia/SpinDiscArt"_s, spin);
        emit spinDiscArtChanged();
    }
}

bool GeorgiaTheme::compactMode() const
{
    // On by default: this is the look the theme is being built for.
    return m_settings->fileValue(u"Georgia/CompactMode"_s, true).toBool();
}

void GeorgiaTheme::setCompactMode(bool compact)
{
    if(compactMode() != compact) {
        m_settings->fileSet(u"Georgia/CompactMode"_s, compact);
        if(compact) {
            // Biography has no button in the compact layout anymore: do not leave its page open
            if(m_sidePanel == SidePanel::Biography) {
                m_sidePanel = SidePanel::Playlist;
            }
            m_backdrop->refresh();
        }
        else {
            // the playlist page only exists in the compact layout: the wide layout shows the
            // playlist beside the art again, so the full-page state must not survive
            m_playlistShown = false;
        }
        emit compactModeChanged();
        emit panelChanged();
    }
}

// The compact layout paints light text and accents on top of a dark, blurred cover. The cover's own
// accent colour is often too dark or too grey to read there, so it is forced into a bright, saturated
// range; a cover with no usable hue falls back to white, which reads on any cover.
QColor GeorgiaTheme::compactAccent() const
{
    const QColor fallback{255, 255, 255};
    const QColor base = palette().g(u"progressBarFill"_s, fallback);
    float h{0}, s{0}, l{0};
    base.getHslF(&h, &s, &l);
    if(h < 0 || s < 0.28F) { // grey cover: no usable hue
        return fallback;
    }
    s = std::clamp(s, 0.55F, 0.90F);
    l = std::clamp(l, 0.58F, 0.74F);
    return QColor::fromHslF(h, s, l);
}

QColor GeorgiaTheme::onAccent(const QColor& accent)
{
    return accent.lightnessF() > 0.5 ? QColor{16, 24, 32} : QColor{255, 255, 255};
}

Backdrop* GeorgiaTheme::backdrop() const
{
    return m_backdrop.get();
}

bool GeorgiaTheme::lyricsShown() const
{
    return m_lyricsShown;
}

void GeorgiaTheme::setLyricsShown(bool shown)
{
    // lyrics are a page of their own in the compact layout: opening them closes the playlist page
    const bool closePlaylist = shown && m_playlistShown;
    if(closePlaylist) {
        m_playlistShown = false;
    }
    if(m_lyricsShown != shown || closePlaylist) {
        m_lyricsShown = shown;
        emit panelChanged();
    }
}

bool GeorgiaTheme::playlistShown() const
{
    return m_playlistShown;
}

// 6в: the compact lower bar's artist line and track title are links into the Library. Both switch the
// active view to the Library page (in the compact layout that is the full-window Library) and then ask
// the library widget to reveal what was clicked. Unlike toggleSidePanel they never toggle the panel
// off: a click always lands on Library. The state change is the one Buttons.topLibrary makes.
// The whole track is passed on rather than a name: the library builds its node names itself (through
// orUnknown and pathFor), so it is the only place that knows exactly which text to look for.
void GeorgiaTheme::showArtistInLibrary(const Track& track)
{
    if(!track.isValid()) {
        return;
    }
    m_sidePanel     = SidePanel::Library;
    m_detailsShown  = false;
    m_lyricsShown   = false;
    m_playlistShown = false;
    emit panelChanged();
    emit libraryArtistRequested(track);
}

void GeorgiaTheme::showAlbumInLibrary(const Track& track)
{
    if(!track.isValid()) {
        return;
    }
    m_sidePanel     = SidePanel::Library;
    m_detailsShown  = false;
    m_lyricsShown   = false;
    m_playlistShown = false;
    emit panelChanged();
    emit libraryAlbumRequested(track);
}

// Compact layout: the top menu's "Up Next" button (it replaces Biography there) opens the Up Next
// page as a full page instead of the album art. The state is still called the playlist page: Up Next
// took the place of the playlist widget on that page (task 6, TASKS_6.md). It closes the other panel
// pages, and they close it.
void GeorgiaTheme::setPlaylistShown(bool shown)
{
    if(shown && (m_detailsShown || m_lyricsShown || m_sidePanel != SidePanel::Playlist)) {
        m_detailsShown  = false;
        m_lyricsShown   = false;
        m_sidePanel     = SidePanel::Playlist;
        m_playlistShown = true;
        emit panelChanged();
        return;
    }
    if(m_playlistShown != shown) {
        m_playlistShown = shown;
        emit panelChanged();
    }
}

bool GeorgiaTheme::lyricsFullLayout() const
{
    return m_settings->fileValue(u"Georgia/LyricsFullLayout"_s, true).toBool();
}

void GeorgiaTheme::setLyricsFullLayout(bool full)
{
    if(lyricsFullLayout() != full) {
        m_settings->fileSet(u"Georgia/LyricsFullLayout"_s, full);
        emit panelChanged();
    }
}

bool GeorgiaTheme::libraryFullLayout() const
{
    return m_settings->fileValue(u"Georgia/LibraryFullLayout"_s, true).toBool();
}

void GeorgiaTheme::setLibraryFullLayout(bool full)
{
    if(libraryFullLayout() != full) {
        m_settings->fileSet(u"Georgia/LibraryFullLayout"_s, full);
        emit panelChanged();
    }
}

bool GeorgiaTheme::lyricsModern() const
{
    return m_settings->fileValue(u"Georgia/LyricsModern"_s, true).toBool();
}

void GeorgiaTheme::setLyricsModern(bool modern)
{
    if(lyricsModern() != modern) {
        m_settings->fileSet(u"Georgia/LyricsModern"_s, modern);
        emit panelChanged();
    }
}

bool GeorgiaTheme::lyricsOnline() const
{
    return m_settings->fileValue(u"Georgia/LyricsOnline"_s, true).toBool();
}

void GeorgiaTheme::setLyricsOnline(bool online)
{
    if(lyricsOnline() != online) {
        m_settings->fileSet(u"Georgia/LyricsOnline"_s, online);
        emit panelChanged();
    }
}

GeorgiaTheme::SidePanel GeorgiaTheme::sidePanel() const
{
    return m_sidePanel;
}

void GeorgiaTheme::toggleSidePanel(SidePanel panel)
{
    // with lyrics open, the button switches to that panel instead of toggling it off
    m_sidePanel    = (m_sidePanel == panel && !m_detailsShown && !m_lyricsShown) ? SidePanel::Playlist : panel;
    m_detailsShown = false;
    m_lyricsShown  = false; // Buttons.topLibrary/topBiography close the lyrics
    m_playlistShown = false; // the compact playlist page is closed by the other panel buttons
    emit panelChanged();
}

void GeorgiaTheme::setDetailsShown(bool shown)
{
    // Buttons.topDetails: closes the lyrics; with lyrics open the button shows Details rather than toggling
    const bool closePlaylist = shown && m_playlistShown;
    if(closePlaylist) {
        m_playlistShown = false;
    }
    if(m_lyricsShown) {
        m_lyricsShown  = false;
        m_detailsShown = true;
        emit panelChanged();
        return;
    }
    if(m_detailsShown != shown || closePlaylist) {
        m_detailsShown = shown;
        emit panelChanged();
    }
}

GeorgiaTheme::Res GeorgiaTheme::resolution() const
{
    const QScreen* screen = QGuiApplication::primaryScreen();
    if(!screen) {
        return Res::HD;
    }
    // Logical size, so fractional/2x scaling behaves like Georgia's HD values scaled by the OS.
    const QSize size = screen->size();
    if(size.width() > 2560 && size.height() > 1600) {
        return Res::UHD;
    }
    if(size.width() >= 2560) {
        return Res::QHD;
    }
    return Res::HD;
}

double GeorgiaTheme::scale(double val) const
{
    return val * (resolution() == Res::UHD ? 2.0 : 1.0);
}

int GeorgiaTheme::scaleI(double val) const
{
    return static_cast<int>(std::lround(scale(val)));
}

double GeorgiaTheme::hdQhd4k(double hd, double qhd, double uhd) const
{
    switch(resolution()) {
        case Res::UHD:
            return uhd;
        case Res::QHD:
            return qhd;
        case Res::HD:
        default:
            return hd;
    }
}

QFont GeorgiaTheme::font(const QString& family, const QString& style, double size, bool bold) const
{
    QFont f{family};
    if(!style.isEmpty()) {
        f.setStyleName(style);
    }
    f.setPixelSize(std::max(1, scaleI(size)));
    f.setBold(bold);
    f.setHintingPreference(QFont::PreferNoHinting);
    return f;
}

QFont GeorgiaTheme::helvetica(const QString& weight, double size) const
{
    if(!m_fontsLoaded) {
        // Fallback when the Georgia fonts were not installed
        QFont f = font(u"Open Sans"_s, {}, size);
        if(weight.startsWith("65"_L1) || weight.startsWith("75"_L1)) {
            f.setWeight(QFont::DemiBold);
        }
        else if(weight.startsWith("45"_L1) || weight.startsWith("35"_L1)) {
            f.setWeight(QFont::Light);
        }
        return f;
    }
    return font(QString::fromLatin1(HelveticaFamily), weight, size);
}

QFont GeorgiaTheme::symbols(double size) const
{
    return font(QString::fromLatin1(SymbolsFamily), {}, size);
}

bool GeorgiaTheme::fontsAvailable() const
{
    return m_fontsLoaded;
}

void GeorgiaTheme::loadFonts()
{
    const QStringList dirs{
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + u"/georgia/fonts"_s,
        QDir::homePath() + u"/.local/share/fooyin/georgia/fonts"_s,
        QCoreApplication::applicationDirPath() + u"/georgia/fonts"_s, // portable fooyin on Windows
    };

    bool helvetica{false};
    for(const QString& dirPath : dirs) {
        const QDir dir{dirPath};
        if(!dir.exists()) {
            continue;
        }
        const auto files = dir.entryInfoList({u"*.ttf"_s, u"*.otf"_s}, QDir::Files);
        for(const QFileInfo& file : files) {
            const int id = QFontDatabase::addApplicationFont(file.absoluteFilePath());
            if(id >= 0 && QFontDatabase::applicationFontFamilies(id).contains(QString::fromLatin1(HelveticaFamily))) {
                helvetica = true;
            }
        }
        if(!files.isEmpty()) {
            break;
        }
    }
    m_fontsLoaded = helvetica;
    if(!m_fontsLoaded) {
        qCWarning(GEORGIA) << "Georgia fonts not found in" << dirs << "- falling back to system fonts";
    }
}

void GeorgiaTheme::handleTrackChanged(const Track& track)
{
    const bool sameAlbumArt = m_track.isValid() && track.isValid() && m_track.albumHash() == track.albumHash()
                           && m_track.directory() == track.directory();
    m_track = track;
    emit trackChanged();

    if(!sameAlbumArt || m_cover.isNull()) {
        requestCover(track);
    }
}

void GeorgiaTheme::handlePlayState(Player::PlayState state)
{
    const bool playing = state != Player::PlayState::Stopped;
    if(playing == m_playing) {
        return;
    }
    m_playing = playing;
    if(!playing) {
        // returnToHomeOnPlaybackStop: back to the playlist view
        if(m_detailsShown || m_lyricsShown || m_playlistShown || m_sidePanel != SidePanel::Playlist) {
            m_detailsShown  = false;
            m_lyricsShown   = false;
            m_playlistShown = false;
            m_sidePanel     = SidePanel::Playlist;
            emit panelChanged();
        }
        ++m_generation;
        m_track = {};
        m_cover = {};
        m_scheme.clear();
        emit trackChanged();
        emit coverChanged();
    }
    recomputeColours();
}

void GeorgiaTheme::requestCover(const Track& track)
{
    const int generation = ++m_generation;
    if(!track.isValid()) {
        applyCover({}, generation);
        return;
    }
    m_coverProvider->trackCoverOriginal(track).then(this, [this, generation](const QPixmap& cover) {
        applyCover(cover, generation);
    });
}

void GeorgiaTheme::applyCover(const QPixmap& cover, int generation)
{
    if(generation != m_generation) {
        return;
    }
    m_cover     = cover;
    m_mainCover = cover;
    m_artIndex  = -1;

    // album folder images for cycling: front/cover/folder first, disc art excluded
    m_artList.clear();
    if(m_track.isValid()) {
        const QDir base{m_track.path()};
        for(const QString& sub : {QString{}, u"Artwork"_s, u"Scans"_s, u"Covers"_s, u"Art"_s}) {
            const QDir dir = sub.isEmpty() ? base : QDir{base.filePath(sub)};
            if(!dir.exists()) {
                continue;
            }
            for(const QFileInfo& f : dir.entryInfoList({u"*.jpg"_s, u"*.jpeg"_s, u"*.png"_s, u"*.webp"_s, u"*.bmp"_s,
                                                        u"*.gif"_s},
                                                       QDir::Files, QDir::Name | QDir::IgnoreCase)) {
                static const QRegularExpression discArt{uR"((^|[^a-z])(cd|disc|vinyl)\d*\.)"_s,
                                                        QRegularExpression::CaseInsensitiveOption};
                if(!discArt.match(f.fileName()).hasMatch()) {
                    m_artList << f.absoluteFilePath();
                }
            }
        }
        static const QRegularExpression front{u"^(front|cover|folder)"_s, QRegularExpression::CaseInsensitiveOption};
        std::ranges::stable_sort(m_artList, [](const QString& a, const QString& b) {
            return front.match(QFileInfo{a}.fileName()).hasMatch() && !front.match(QFileInfo{b}.fileName()).hasMatch();
        });
    }
    emit coverChanged();

    if(cover.isNull()) {
        m_scheme.clear();
        recomputeColours();
        return;
    }

    const QImage image = cover.toImage();
    QtConcurrent::run([image]() { return extractColourScheme(image, 14); })
        .then(this, [this, generation](const std::vector<SchemeColour>& scheme) {
            if(generation != m_generation) {
                return;
            }
            m_scheme = scheme;
            recomputeColours();
        });
}

void GeorgiaTheme::cycleAlbumArt(int step)
{
    // the embedded/main cover counts as the first image when the folder has no images of its own
    const int count = static_cast<int>(m_artList.size());
    if(count == 0 || (count == 1 && !m_mainCover.isNull())) {
        return;
    }
    const int total = count + (m_mainCover.isNull() ? 0 : 1);
    int position    = m_artIndex + (m_mainCover.isNull() ? 0 : 1); // 0 = main cover
    position        = ((position - step) % total + total) % total;  // wheel up = previous
    m_artIndex      = position - (m_mainCover.isNull() ? 0 : 1);
    if(m_artIndex < 0) {
        m_cover = m_mainCover;
    }
    else {
        QPixmap pix;
        if(!pix.load(m_artList.at(m_artIndex))) {
            return;
        }
        m_cover = pix;
    }
    emit coverChanged();
}

// MainUI.loadFlagImage: ISO code -> country name -> images/flags/<Name>.png
QString GeorgiaTheme::countryFlagPath(const QString& country)
{
    static const QJsonObject codes = [] {
        QFile file{u":/georgia/countrycodes.json"_s};
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject{};
    }();
    QString name = country.trimmed();
    if(name.size() == 2) {
        name = codes.value(name.toUpper()).toString(name);
    }
    name.replace(u' ', u'-');
    const QString path = u":/georgia/images/flags/%1.png"_s.arg(name);
    return QFile::exists(path) ? path : QString{};
}

QColor GeorgiaTheme::primaryColourFor(const QImage& image) const
{
    if(image.isNull() || !m_engine->isValid()) {
        return {};
    }
    const auto scheme = extractColourScheme(image.scaled(250, 250, Qt::KeepAspectRatio, Qt::SmoothTransformation), 14);
    if(scheme.empty()) {
        return {};
    }
    return m_engine->compute(scheme, true, colourSettings()).p(u"row_nowplaying_bg"_s, QColor{});
}

const QStringList& GeorgiaTheme::themeKeys()
{
    static const QStringList keys{u"white"_s, u"black"_s, u"reborn"_s, u"random"_s, u"blue"_s, u"darkblue"_s,
                                  u"red"_s,   u"cream"_s, u"nblue"_s,  u"ngreen"_s, u"nred"_s, u"ngold"_s};
    return keys;
}

const QStringList& GeorgiaTheme::themeNames()
{
    static const QStringList names{u"White"_s, u"Black"_s,     u"Reborn"_s,     u"Random"_s,   u"Blue"_s,     u"Dark blue"_s,
                                   u"Red"_s,   u"Cream"_s,     u"Neon blue"_s,  u"Neon green"_s, u"Neon red"_s, u"Neon gold"_s};
    return names;
}

const QStringList& GeorgiaTheme::styleKeys()
{
    static const QStringList keys{u"styleAlternative"_s,       u"styleAlternative2"_s,     u"styleBlackAndWhite"_s,
                                  u"styleBlackAndWhite2"_s,    u"styleBlackAndWhiteReborn"_s, u"styleBlackReborn"_s,
                                  u"styleRebornWhite"_s,       u"styleRebornBlack"_s,      u"styleRebornFusion"_s,
                                  u"styleRebornFusion2"_s,     u"styleRebornFusionAccent"_s, u"styleRandomPastel"_s,
                                  u"styleRandomDark"_s,        u"styleRandomNeon"_s};
    return keys;
}

const QStringList& GeorgiaTheme::styleNames()
{
    static const QStringList names{u"Alternative"_s,      u"Alternative 2"_s,     u"Black and white"_s,
                                   u"Black and white 2"_s, u"Black and white reborn"_s, u"Black reborn"_s,
                                   u"Reborn white"_s,     u"Reborn black"_s,      u"Reborn fusion"_s,
                                   u"Reborn fusion 2"_s,  u"Reborn fusion accent"_s, u"Random pastel"_s,
                                   u"Random dark"_s,      u"Random neon"_s};
    return names;
}

QString GeorgiaTheme::themeKey() const
{
    const QString key = m_settings->fileValue(u"Georgia/Theme"_s, u"reborn"_s).toString();
    return themeKeys().contains(key) ? key : u"reborn"_s;
}

void GeorgiaTheme::setThemeKey(const QString& key)
{
    m_settings->fileSet(u"Georgia/Theme"_s, key);
    // styles that only exist for some themes are dropped (gr-menu.js styleOptions)
    const QString style = styleKey();
    if((style.startsWith("styleReborn"_L1) || style == "styleBlackReborn"_L1 || style == "styleBlackAndWhiteReborn"_L1)
       && key != "reborn"_L1) {
        m_settings->fileSet(u"Georgia/Style"_s, QString{});
    }
    if(style.startsWith("styleRandom"_L1) && key != "random"_L1) {
        m_settings->fileSet(u"Georgia/Style"_s, QString{});
    }
    recomputeColours();
}

QString GeorgiaTheme::styleKey() const
{
    const QString key = m_settings->fileValue(u"Georgia/Style"_s, QString{}).toString();
    return styleKeys().contains(key) ? key : QString{};
}

void GeorgiaTheme::setStyleKey(const QString& key)
{
    m_settings->fileSet(u"Georgia/Style"_s, key);
    recomputeColours();
}

bool GeorgiaTheme::nightStyle() const
{
    return m_settings->fileValue(u"Georgia/StyleNight"_s, false).toBool();
}

void GeorgiaTheme::setNightStyle(bool night)
{
    m_settings->fileSet(u"Georgia/StyleNight"_s, night);
    recomputeColours();
}

int GeorgiaTheme::themeBrightness() const
{
    return m_settings->fileValue(u"Georgia/ThemeBrightness"_s, 0).toInt();
}

void GeorgiaTheme::setThemeBrightness(int percent)
{
    m_settings->fileSet(u"Georgia/ThemeBrightness"_s, percent);
    recomputeColours();
}

// every flag is passed each time: georgiaComputeColors keeps grSet between calls
QVariantMap GeorgiaTheme::colourSettings() const
{
    QVariantMap settings;
    const QString theme = themeKey();
    const QString style = styleKey();
    settings[u"theme"_s] = theme;
    for(const QString& key : styleKeys()) {
        settings[key] = key == style;
    }
    settings[u"styleDefault"_s]    = style.isEmpty() && !nightStyle();
    settings[u"styleNighttime"_s]  = nightStyle() && (theme == "reborn"_L1 || theme == "random"_L1);
    const int brightness           = themeBrightness();
    settings[u"themeBrightness"_s] = brightness == 0 ? QVariant{u"default"_s} : QVariant{brightness};
    return settings;
}

void GeorgiaTheme::recomputeColours()
{
    // Georgia only uses dynamic colours while something is playing and art exists.
    m_palette = m_engine->compute(m_playing ? m_scheme : std::vector<SchemeColour>{}, m_playing && !m_scheme.empty(),
                                  colourSettings());
    emit paletteChanged();
}
} // namespace Fooyin::Georgia
