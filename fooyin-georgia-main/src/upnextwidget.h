#pragma once

#include <core/track.h>
#include <gui/fywidget.h>

#include <QHash>
#include <QPixmap>
#include <QPointF>
#include <QSet>
#include <QString>

#include <cstdint>
#include <vector>

class QEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QShowEvent;
class QWheelEvent;

namespace Fooyin {
class CoverProvider;
class CoverRepository;
class Playlist;
class PlaylistHandler;
} // namespace Fooyin

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * The compact layout's Up Next page (opened by the top menu's "Playlist" button): the playing track,
 * then the tracks that will play next, taken from fooyin's own playback order. The order is what
 * Playlist::nextIndexFrom() returns for the current mode (shuffle included: the shuffle order is a
 * concrete permutation held by the playlist, so the following tracks are known in advance), with the
 * manual playback queue listed first.
 */
class UpNextWidget : public FyWidget
{
    Q_OBJECT

public:
    UpNextWidget(GeorgiaTheme* theme, PlaylistHandler* playlistHandler, CoverRepository* coverRepository,
                 QWidget* parent = nullptr);
    ~UpNextWidget() override;

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Row
    {
        Track track;
        Playlist* playlist{nullptr};
        int playlistIndex{-1};
        uint64_t queueItemId{0};
        bool fromQueue{false};
    };

    void rebuild();
    void requestRebuild();
    //! thumbnail from the cache, or an empty pixmap while the asynchronous request is in flight
    [[nodiscard]] QPixmap trackCover(const Track& track);
    [[nodiscard]] double rowHeight() const;
    [[nodiscard]] double rowsTop() const;
    [[nodiscard]] int totalRows() const;
    [[nodiscard]] double contentHeight() const;
    [[nodiscard]] double maxScroll() const;
    [[nodiscard]] int rowAt(const QPointF& pos) const;
    void setScroll(double value);
    void playRow(const Row& row);

    GeorgiaTheme* m_theme;
    PlaylistHandler* m_playlistHandler;
    CoverProvider* m_coverProvider;

    QHash<QString, QPixmap> m_covers; // album key -> thumbnail
    QSet<QString> m_coverRequests;    // keys whose thumbnail has been asked for
    Track m_currentTrack;
    bool m_hasCurrent{false};
    std::vector<Row> m_rows;
    QString m_message;
    bool m_pendingRebuild{true};
    double m_scroll{0};
    int m_hoverRow{-1};
};
} // namespace Fooyin::Georgia
