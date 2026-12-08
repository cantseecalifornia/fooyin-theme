#pragma once

#include <core/track.h>
#include <gui/fywidget.h>

#include <QEvent>
#include <QHash>
#include <QObject>
#include <QPixmap>
#include <QPoint>
#include <QRectF>
#include <QSet>
#include <QVariantAnimation>

#include <memory>
#include <vector>

class QLineEdit;
class QPainter;
class QShowEvent;
class QTimer;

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
 * Georgia-ReBORN's Library panel (lib-populate.js): a custom-drawn tree with the 'Clean +|-' nodes,
 * search box, item counts, now playing highlight and Georgia's library colours.
 */
class LibraryWidget : public FyWidget
{
    Q_OBJECT

public:
    LibraryWidget(GeorgiaTheme* theme, MusicLibrary* library, TrackSelectionController* selection,
                  CoverRepository* covers, QWidget* parent = nullptr);
    ~LibraryWidget() override;

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;
    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;

    // * 6в: the compact lower bar links into the library * //
    //! narrow the panel to this track's artist and open its node (the grid then lists its albums)
    void revealArtist(const Track& track);
    //! narrow the panel to this track's album, expand it and select the track
    void revealAlbum(const Track& track);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    //! the search box has the focus when the page opens; browsing keys are handed back to the list
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    enum class View : uint8_t
    {
        Artist = 0,
        AlbumArtist,
        AlbumArtistAlbum,
        Album,
        Genre,
        Year,
        Label,
    };

    struct Node
    {
        QString name;
        int level{0};
        Node* parent{nullptr};
        std::vector<std::unique_ptr<Node>> children;
        std::vector<int> tracks; // indexes into m_tracks
        bool expanded{false};
        bool leaf{false};
    };

    // album art grid (libSet.albumArtShow, labels at the bottom)
    struct Album
    {
        QString title;
        QString artist;
        std::vector<int> tracks;
    };
    void buildAlbums();
    [[nodiscard]] int gridColumns() const;
    [[nodiscard]] double cellWidth() const;
    [[nodiscard]] double cellHeight() const;
    [[nodiscard]] int albumAt(const QPoint& pos) const;
    [[nodiscard]] double contentHeight() const;
    void paintGrid(QPainter& p);
    [[nodiscard]] QPixmap albumCover(int index);
    void selectAlbum(int index);

    void reload();
    void rebuild();
    void flatten();
    void flattenNode(Node* node);
    // * 6в: revealing an artist or an album in the panel * //
    //! put `text` in the search box and rebuild once, cancelling the debounce timer's second rebuild
    //! (that one would drop the selection the reveal has just made)
    void applyRevealFilter(const QString& text);
    //! the leaf node of this track, or nullptr when the current filter does not contain it
    [[nodiscard]] Node* nodeForTrack(const Track& track) const;
    //! open the node and every node above it, then rebuild the visible row list
    void expandTo(Node* node);
    //! scroll the row list so that this node is on screen
    void scrollToRow(Node* node);
    [[nodiscard]] QStringList pathFor(const Track& track) const;
    [[nodiscard]] QString leafName(const Track& track) const;
    [[nodiscard]] int rowHeight() const;
    [[nodiscard]] int searchHeight() const;
    [[nodiscard]] int rowAt(const QPoint& pos) const;
    //! scrollbar strip on the right edge: the drawn thumb, its hit box and the drag arithmetic
    [[nodiscard]] double scrollThumbTop() const;
    [[nodiscard]] double scrollThumbHeight() const;
    [[nodiscard]] QRectF scrollTrack() const;
    [[nodiscard]] bool inScrollbar(const QPoint& pos) const;
    void scrollToThumbTop(double thumbTop);
    void scrollFromPosition(const QPoint& pos);
    void drawScrollbar(QPainter& p);
    [[nodiscard]] TrackList tracksOf(const Node* node) const;
    [[nodiscard]] bool containsPlaying(const Node* node) const;
    void setScroll(double value, bool animate);
    void toggle(Node* node);
    void select(Node* node);
    void play(Node* node);

    GeorgiaTheme* m_theme;
    MusicLibrary* m_library;
    TrackSelectionController* m_selection;
    WidgetContext* m_context;
    QLineEdit* m_search;
    //! the search debounce timer: 6в's reveal stops it, so its rebuild cannot undo the reveal
    QTimer* m_searchTimer{nullptr};

    View m_view{View::Artist};
    TrackList m_tracks;
    std::unique_ptr<Node> m_root;
    std::vector<Node*> m_rows;
    Node* m_selected{nullptr};
    int m_hover{-1};
    double m_scroll{0};
    double m_scrollTarget{0};
    QVariantAnimation* m_scrollAnim{nullptr};
    //! scrollbar drag: the grab offset from the thumb top, and whether the pointer is in the strip
    bool m_scrollbarDrag{false};
    double m_scrollbarGrab{0};
    bool m_scrollbarHover{false};
    int m_playingId{-1};

    bool m_grid{true};
    std::vector<Album> m_albums;
    int m_selectedAlbum{-1};
    int m_hoverAlbum{-1};
    CoverProvider* m_coverProvider;
    QHash<QString, QPixmap> m_covers;
    QSet<QString> m_coverRequests;
};
} // namespace Fooyin::Georgia
