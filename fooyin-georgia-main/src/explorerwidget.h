#pragma once

#include <core/track.h>

#include <QHash>
#include <QPixmap>
#include <QSet>
#include <QWidget>

#include <vector>

class QVariantAnimation;

namespace Fooyin {
class CoverProvider;
class CoverRepository;
class MusicLibrary;
class TrackSelectionController;
class WidgetContext;
} // namespace Fooyin

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's Library Explorer (lib-explorer.js): a full panel artist page (album grid) and album
 * page (header, genre/label subheader, disc grouped track list) with tabs and a close button.
 * The online views (missing releases, similar artists) are not ported.
 */
class ExplorerWidget : public QWidget
{
    Q_OBJECT

public:
    ExplorerWidget(GeorgiaTheme* theme, MusicLibrary* library, TrackSelectionController* selection,
                   CoverRepository* covers, QWidget* parent = nullptr);

    void showArtist(const QString& artist);
    void showAlbum(const Track& track);
    void showNowPlaying(bool album);

signals:
    void closeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    enum class View : uint8_t
    {
        Artist,
        Album,
    };

    struct AlbumEntry
    {
        QString title;
        QString year;
        TrackList tracks;
    };

    struct Row // album view layout item: a disc header or a track
    {
        bool disc{false};
        int index{-1}; // track index, or disc group index
        double y{0};
        double h{0};
    };

    struct Colours
    {
        QColor bg, line, text, textHovered, rowPlayingBg, sideMarker, closeBg, star;
        bool light{false};
    };

    struct Hit
    {
        enum Kind : uint8_t
        {
            None,
            Close,
            Artist,
            AlbumItem,
            TrackRow,
            TabArtist,
            TabNow,
        } kind{None};
        int index{-1};
    };

    void loadArtist(const QString& artist);
    void loadAlbum(const TrackList& tracks);
    [[nodiscard]] TrackList tracksOfArtist(const QString& artist) const;
    [[nodiscard]] TrackList tracksOfAlbum(const Track& track) const;
    void buildRows();
    void requestArtwork();
    void requestThumb(int index);
    void updateColours();
    void layoutMetrics();
    void setScroll(double value, bool animate);
    [[nodiscard]] double contentHeight() const;
    [[nodiscard]] Hit hitTest(const QPointF& pos) const;
    [[nodiscard]] bool isPlaying(const Track& track) const;
    [[nodiscard]] int playingIndex() const;
    void play(int trackIndex);
    void openGridItem(int index);

    void paintHeader(QPainter& p);
    void paintAlbumRows(QPainter& p);
    void paintAlbumGrid(QPainter& p);
    void paintTabs(QPainter& p);
    void paintStars(QPainter& p, double rating, const QFont& font, double x, double y, double size);

    GeorgiaTheme* m_theme;
    MusicLibrary* m_library;
    TrackSelectionController* m_selection;
    WidgetContext* m_context;
    CoverProvider* m_coverProvider;

    View m_view{View::Artist};
    QString m_artist;
    QString m_album;
    QString m_year;
    QStringList m_subheader; // genres then labels
    int m_genreCount{0};
    double m_albumRating{0};
    QString m_country;
    std::vector<AlbumEntry> m_albums; // artist view
    TrackList m_tracks;               // album view, sorted by disc/track
    std::vector<std::pair<QString, std::vector<int>>> m_discs;
    std::vector<Row> m_rows;

    QPixmap m_artwork;
    QHash<int, QPixmap> m_thumbs;
    QSet<int> m_thumbRequests;
    int m_requestGeneration{0};
    Colours m_col;

    // metrics (lib-explorer.js setMainMetrics / setColumnMetrics)
    double m_margin{0};
    QRectF m_art;
    QRectF m_column;
    double m_headerLine{0};
    double m_headerY{0};
    double m_sepPad{0};
    double m_infoY{0};
    double m_infoH{0};
    double m_viewportY{0};
    double m_viewportH{0};
    double m_tabsY{0};
    double m_trackH{0};
    double m_discH{0};
    double m_thumb{0};
    double m_thumbGap{0};
    double m_thumbMargin{0};
    double m_gridRowH{0};
    int m_gridColumns{1};
    QRectF m_closeRect;
    QRectF m_tabArtist;
    QRectF m_tabNow;

    double m_scroll{0};
    double m_scrollTarget{0};
    QVariantAnimation* m_scrollAnim;
    Hit m_hover;
    int m_selected{-1};
};
} // namespace Fooyin::Georgia
