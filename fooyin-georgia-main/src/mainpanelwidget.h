#pragma once

#include <gui/fywidget.h>

namespace Fooyin::Georgia {
class ExplorerWidget;
class ArtworkWidget;
class DetailsWidget;
class GeorgiaTheme;
class LyricsWidget;
class BiographyWidget;
class PlaylistWidget;
class UpNextWidget;

/*!
 * Georgia-ReBORN's Default layout body: album art in the left half, playlist in the right half.
 * The boundary is always at half the width (MainUI.getPanelX), which a fooyin splitter can't guarantee.
 */
class MainPanelWidget : public FyWidget
{
    Q_OBJECT

public:
    void setExplorer(ExplorerWidget* explorer);

    MainPanelWidget(GeorgiaTheme* theme, ArtworkWidget* artwork, PlaylistWidget* playlist, UpNextWidget* upNext,
                    DetailsWidget* details, BiographyWidget* biography, FyWidget* library, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;
    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void updatePanels();
    void placeLyrics();
    void styleLibrary();

    GeorgiaTheme* m_theme;
    DetailsWidget* m_details;
    ArtworkWidget* m_artwork;
    PlaylistWidget* m_playlist;
    //! compact layout: the full-page list on the "Playlist" button is Up Next, not the playlist widget
    UpNextWidget* m_upNext;
    LyricsWidget* m_lyrics;
    BiographyWidget* m_biography;
    FyWidget* m_library; // GeorgiaLibrary
    ExplorerWidget* m_explorer{nullptr};
};
} // namespace Fooyin::Georgia
