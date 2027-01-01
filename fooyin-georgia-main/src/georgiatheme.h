#pragma once

#include "colorengine.h"

#include <core/player/playerdefs.h>
#include <core/track.h>

#include <QColor>
#include <QFont>
#include <QObject>
#include <QPixmap>

#include <memory>

namespace Fooyin {
class CoverProvider;
class CoverRepository;
class PlayerController;
class PlaylistHandler;
class SettingsManager;
} // namespace Fooyin

namespace Fooyin::Georgia {
class Backdrop;

/*!
 * Shared state for all Georgia widgets: the current track, its album art and the
 * colour palette produced by Georgia-ReBORN's colour engine.
 */
class GeorgiaTheme : public QObject
{
    Q_OBJECT

public:
    enum class Res : uint8_t
    {
        HD,
        QHD,
        UHD
    };

    GeorgiaTheme(PlayerController* playerController, CoverRepository* coverRepository, SettingsManager* settings,
                 QObject* parent = nullptr);
    ~GeorgiaTheme() override;

    [[nodiscard]] PlayerController* player() const;
    void setPlaylistHandler(PlaylistHandler* handler);
    [[nodiscard]] QString playingPlaylistName() const;
    [[nodiscard]] SettingsManager* settings() const;
    [[nodiscard]] const Palette& palette() const;
    [[nodiscard]] const QPixmap& cover() const;
    //! Georgia's album art cycling (albumArtCycleMouseWheel): other images in the album folder
    void cycleAlbumArt(int step);
    //! MainUI.loadFlagImage: ISO code or country name -> embedded flag image ("" when unknown)
    static QString countryFlagPath(const QString& country);
    //! The colour Georgia's engine would pick as primary (pl.col.row_nowplaying_bg) for an image
    [[nodiscard]] QColor primaryColourFor(const QImage& image) const;

    // Georgia's Theme / Style / Brightness options (grSet.theme, grSet.style*, grSet.themeBrightness)
    static const QStringList& themeKeys();
    static const QStringList& themeNames();
    static const QStringList& styleKeys();  // colour styles (the drawing styles bevel/blend/gradient aren't ported)
    static const QStringList& styleNames();
    [[nodiscard]] QString themeKey() const;
    void setThemeKey(const QString& key);
    [[nodiscard]] QString styleKey() const; // empty: Default
    void setStyleKey(const QString& key);
    [[nodiscard]] bool nightStyle() const;
    void setNightStyle(bool night);
    [[nodiscard]] int themeBrightness() const; // 0: default
    void setThemeBrightness(int percent);
    [[nodiscard]] QVariantMap colourSettings() const;
    [[nodiscard]] const Track& track() const;
    [[nodiscard]] bool isPlaying() const;

    // * Panel state (grm.ui.displayDetails / displayLibrary / displayBiography) * //
    enum class SidePanel : uint8_t
    {
        Playlist,
        Library,
        Biography
    };
    [[nodiscard]] SidePanel sidePanel() const;
    void toggleSidePanel(SidePanel panel); // Buttons.topLibrary / topBiography
    [[nodiscard]] bool detailsShown() const;
    void setDetailsShown(bool shown);
    [[nodiscard]] bool lyricsShown() const; // grm.ui.displayLyrics
    void setLyricsShown(bool shown);
    //! compact layout: the top menu's "Up Next" button (the Biography slot there) opens the Up Next
    //! page as a full page over the art. The name says "playlist" for historical reasons: the state
    //! is now the Up Next page (see UpNextWidget); the playlist widget itself is only used in the
    //! wide layout.
    [[nodiscard]] bool playlistShown() const;
    void setPlaylistShown(bool shown);
    //! 6в: the compact lower bar's artist line / track title was clicked, so the Library panel is
    //! opened on it. Unlike toggleSidePanel these never close the panel again: the click always lands
    //! on Library, and the signals below tell the library widget what to reveal there.
    void showArtistInLibrary(const Track& track);
    void showAlbumInLibrary(const Track& track);

    // grSet.spinDiscArt (persisted in fooyin.conf as Georgia/SpinDiscArt)
    [[nodiscard]] bool spinDiscArt() const;
    void setSpinDiscArt(bool spin);

    // * Compact layout (Georgia/CompactMode, on by default) * //
    //! narrow window: one big rounded cover filling the window, playlist hidden, column lower bar
    [[nodiscard]] bool compactMode() const;
    void setCompactMode(bool compact);
    //! accent colour for the compact layout: the cover's accent, made bright and saturated enough to
    //! stand out on the dark backdrop; white when the cover has no usable colour
    [[nodiscard]] QColor compactAccent() const;
    //! icon colour that reads on top of an accent-filled shape
    [[nodiscard]] static QColor onAccent(const QColor& accent);
    //! the blurred cover behind every panel of the compact layout (null when compact mode is off)
    [[nodiscard]] Backdrop* backdrop() const;

    // grSet.lyricsLayout: true = 'full' (own panel), false = 'normal' (over the album art)
    [[nodiscard]] bool lyricsFullLayout() const;
    void setLyricsFullLayout(bool full);
    // lyrics look: modern (blurred cover, left-aligned) or Georgia's classic
    // grSet.libraryLayout: 'full' (whole panel) or 'normal' (beside the album art)
    [[nodiscard]] bool libraryFullLayout() const;
    void setLibraryFullLayout(bool full);
    [[nodiscard]] bool lyricsModern() const;
    void setLyricsModern(bool modern);
    // fetch missing lyrics from LRCLIB
    [[nodiscard]] bool lyricsOnline() const;
    void setLyricsOnline(bool online);

    // * Georgia metrics helpers (gr-helpers.js SCALE / HD_QHD_4K) * //
    [[nodiscard]] Res resolution() const;
    [[nodiscard]] double scale(double val) const;
    [[nodiscard]] int scaleI(double val) const;
    [[nodiscard]] double hdQhd4k(double hd, double qhd, double uhd) const;

    // Georgia's Font(name, size): pixel size scaled like SCALE().
    [[nodiscard]] QFont font(const QString& family, const QString& style, double size, bool bold = false) const;
    [[nodiscard]] QFont helvetica(const QString& weight, double size) const; // weight: "45 Light", "65 Medium" ...
    [[nodiscard]] QFont symbols(double size) const;
    [[nodiscard]] bool fontsAvailable() const;

Q_SIGNALS:
    void paletteChanged();
    void coverChanged();
    void trackChanged();
    void panelChanged();
    //! Library Explorer requests (from the library panel or the top menu)
    void explorerArtistRequested(const QString& artist);
    void explorerAlbumRequested(const Fooyin::Track& track);
    void explorerNowPlayingRequested(bool album);
    //! 6в: the Library panel must open on this artist / this track's album. Emitted after the panel
    //! has been switched, so the library widget is visible by the time it reveals the node.
    void libraryArtistRequested(const Fooyin::Track& track);
    void libraryAlbumRequested(const Fooyin::Track& track);
    void spinDiscArtChanged();
    //! compact mode was turned on or off: the layout must be rebuilt
    void compactModeChanged();

private:
    void loadFonts();
    void handleTrackChanged(const Track& track);
    void handlePlayState(Player::PlayState state);
    void requestCover(const Track& track);
    void applyCover(const QPixmap& cover, int generation);
    void recomputeColours();

    PlayerController* m_player;
    PlaylistHandler* m_playlistHandler{nullptr};
    SettingsManager* m_settings;
    CoverProvider* m_coverProvider;
    std::unique_ptr<ColorEngine> m_engine;

    Track m_track;
    QPixmap m_cover;
    QPixmap m_mainCover;       // the cover the colours come from
    QStringList m_artList;     // images in the album folder
    int m_artIndex{-1};        // -1: main cover
    std::vector<SchemeColour> m_scheme;
    Palette m_palette;
    bool m_playing{false};
    int m_generation{0};
    bool m_fontsLoaded{false};
    bool m_detailsShown{false};
    SidePanel m_sidePanel{SidePanel::Playlist};
    bool m_lyricsShown{false};
    bool m_playlistShown{false};
    std::unique_ptr<Backdrop> m_backdrop;
};
} // namespace Fooyin::Georgia
