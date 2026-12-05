#pragma once

#include <core/track.h>
#include <gui/fywidget.h>

#include <QBasicTimer>
#include <QVariantAnimation>
#include <QHash>
#include <QPixmap>

#include <set>
#include <vector>

namespace Fooyin {
class CoverProvider;
class CoverRepository;
class CurrentPlaylistController;
class Playlist;
class PlaylistHandler;
class PlaylistInteractor;
class TrackSelectionController;
class WidgetContext;
} // namespace Fooyin

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's playlist panel (pl-list-header.js / pl-list-row.js): album headers with
 * cover, artist, album, date and info line, followed by the track rows.
 */
class PlaylistWidget : public FyWidget
{
    Q_OBJECT

public:
    PlaylistWidget(GeorgiaTheme* theme, PlaylistHandler* playlistHandler, CurrentPlaylistController* playlistController,
                   TrackSelectionController* selectionController, CoverRepository* coverRepository,
                   PlaylistInteractor* interactor, QWidget* parent = nullptr);
    ~PlaylistWidget() override;

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;
    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    bool event(QEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    struct Group
    {
        int first{0};
        int count{0};
        uint64_t duration{0};
    };
    struct Item
    {
        bool header{false};
        int group{0};
        int index{-1}; // playlist index for rows; first track for disc headers
        int indexInGroup{0};
        int y{0};
        int h{0};
        bool disc{false}; // PlaylistDiscHeader
        int discCount{0};
        QString discTitle;
    };

    void rebuild();
    void updateGeometry();
    [[nodiscard]] Playlist* playlist() const;
    [[nodiscard]] int rowHeight() const;
    [[nodiscard]] int headerHeight() const;
    [[nodiscard]] int plmanHeight() const;
    [[nodiscard]] QRect listRect() const;
    [[nodiscard]] int maxScroll() const;
    void setScroll(int value);
    void scrollTo(int value); // animated (grSet.playlistSmoothScrolling, 300ms ease-out)
    [[nodiscard]] int itemAt(const QPoint& pos) const;
    [[nodiscard]] bool isPlayingIndex(int index) const;
    [[nodiscard]] bool groupIsPlaying(int group) const;
    [[nodiscard]] bool scrollbarVisible() const;
    [[nodiscard]] QRectF scrollbarThumb() const;

    void drawHeader(QPainter& p, const Item& item, int y);
    void drawRow(QPainter& p, const Item& item, int y);
    void drawDiscHeader(QPainter& p, const Item& item, int y);
    void drawPlman(QPainter& p);
    void drawScrollbar(QPainter& p);

    enum class SortBy : uint8_t
    {
        AlbumArtistDateAlbum,
        Artist,
        Album,
        Title,
        TrackNumber,
        Date,
        Genre,
        Path,
        Random,
        Reverse,
    };

    void setPlaylist(Playlist* playlist, bool recordHistory = true);
    void jumpSearch(const QString& text);
    [[nodiscard]] QRectF historyButton(bool forward) const;
    void showPlaylistMenu(const QPoint& globalPos);
    void addSortMenu(QMenu* menu);
    void sortPlaylist(SortBy by);
    void updateDrop(const QPoint& pos);
    void finishDrop();
    void selectIndexes(const std::set<int>& indexes);
    void updateSelectionController();
    void playIndex(int index);
    void ensureVisible(int index);
    void scrollToPlaying();
    [[nodiscard]] QPixmap groupCover(int group);

    GeorgiaTheme* m_theme;
    PlaylistHandler* m_playlistHandler;
    CurrentPlaylistController* m_playlistController;
    TrackSelectionController* m_selectionController;
    CoverProvider* m_coverProvider;
    PlaylistInteractor* m_interactor;
    bool m_externalDrag{false};
    WidgetContext* m_context;

    std::vector<Group> m_groups;
    std::vector<Item> m_items;
    int m_contentHeight{0};
    int m_scroll{0};
    int m_scrollTarget{0};
    QVariantAnimation* m_scrollAnim{nullptr};

    // drag & drop reordering (PlaylistSelectionHandler.drag)
    QPoint m_pressPos;
    std::set<int> m_pendingSelect; // click on an already selected item: collapse selection on release
    bool m_dragCandidate{false};
    bool m_dragging{false};
    int m_dropIndex{-1};       // playlist index the tracks are inserted before
    int m_dropLineY{-1};       // content y of the drop line
    bool m_dropBoundary{false}; // autoscrolling at the list edge (row_drag_line_reached)
    QBasicTimer m_autoScrollTimer;
    int m_playlistDbId{-1};
    // PlaylistHistory (showPlaylistHistory)
    std::vector<int> m_history;
    int m_historyPos{-1};
    // JumpSearch
    QString m_jumpText;
    bool m_jumpFound{true};
    QBasicTimer m_jumpTimer; // playlist shown by this panel (Georgia's plman.ActivePlaylist)
    std::set<int> m_selected;
    int m_focus{-1};
    int m_anchor{-1};
    int m_hoverItem{-1};
    bool m_plmanHover{false};
    bool m_scrollbarHover{false};
    bool m_scrollDrag{false};
    int m_scrollDragOffset{0};
    int m_plmanAlpha{0};
    QBasicTimer m_plmanTimer;

    QHash<QString, QPixmap> m_covers; // album key -> scaled cover
    std::set<QString> m_coverRequests;
};
} // namespace Fooyin::Georgia
