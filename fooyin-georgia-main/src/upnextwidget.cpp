#include "upnextwidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"
#include "glassstyle.h"

#include <core/coresettings.h>
#include <core/player/playbackqueue.h>
#include <core/player/playercontroller.h>
#include <core/playlist/playlist.h>
#include <core/playlist/playlisthandler.h>
#include <gui/coverprovider.h>
#include <utils/settings/settingsmanager.h>

#include <QChar>
#include <QColor>
#include <QEvent>
#include <QFont>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRectF>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSize>
#include <QString>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace Qt::StringLiterals;

namespace {
constexpr int MaxUpcoming = 50;

// utils.FormatDuration, as in the playlist panel: m:ss, or h:mm:ss for long tracks
QString formatDuration(uint64_t ms)
{
    const uint64_t total = (ms + 500) / 1000;
    const uint64_t h     = total / 3600;
    const uint64_t m     = (total % 3600) / 60;
    const uint64_t s     = total % 60;
    if(h > 0) {
        return u"%1:%2:%3"_s.arg(h).arg(m, 2, 10, QChar{u'0'}).arg(s, 2, 10, QChar{u'0'});
    }
    return u"%1:%2"_s.arg(m).arg(s, 2, 10, QChar{u'0'});
}
} // namespace

namespace Fooyin::Georgia {
UpNextWidget::UpNextWidget(GeorgiaTheme* theme, PlaylistHandler* playlistHandler, CoverRepository* coverRepository,
                           QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
    , m_playlistHandler{playlistHandler}
    , m_coverProvider{new CoverProvider(coverRepository, this)}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);
    m_coverProvider->setUsePlaceholder(false);
    // A cover that was still loading when the row was first drawn is delivered here: drop the cached
    // "no cover" entry and repaint, so a failed request can be retried and a new cover shows up.
    QObject::connect(m_coverProvider, &CoverProvider::coverAdded, this, [this](const Track& track) {
        const QString key = track.albumHash() + track.directory();
        m_covers.remove(key);
        m_coverRequests.remove(key);
        update();
    });

    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, &UpNextWidget::requestRebuild);
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, &UpNextWidget::requestRebuild);
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));

    auto* player = m_theme->player();
    QObject::connect(player, &PlayerController::playStateChanged, this,
                     [this](Player::PlayState, Player::PlayState) { requestRebuild(); });
    QObject::connect(player, &PlayerController::playModeChanged, this, &UpNextWidget::requestRebuild);
    QObject::connect(player, &PlayerController::playbackQueueModeChanged, this, &UpNextWidget::requestRebuild);
    QObject::connect(player, &PlayerController::trackQueueChanged, this, &UpNextWidget::requestRebuild);
    QObject::connect(player, &PlayerController::tracksQueued, this, &UpNextWidget::requestRebuild);
    QObject::connect(player, &PlayerController::tracksDequeued, this, &UpNextWidget::requestRebuild);
    QObject::connect(player, &PlayerController::trackIndexesDequeued, this, &UpNextWidget::requestRebuild);

    if(m_playlistHandler) {
        const auto onPlaylistChanged = [this](Playlist*) { requestRebuild(); };
        QObject::connect(m_playlistHandler, &PlaylistHandler::tracksAdded, this,
                         [onPlaylistChanged](Playlist* pl, const auto&, int) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::tracksRemoved, this,
                         [onPlaylistChanged](Playlist* pl, const auto&) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::tracksPatched, this,
                         [onPlaylistChanged](Playlist* pl, const auto&...) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::tracksChanged, this,
                         [onPlaylistChanged](Playlist* pl, const auto&...) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::tracksUpdated, this,
                         [onPlaylistChanged](Playlist* pl, const auto&) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::playlistUpdated, this,
                         [onPlaylistChanged](Playlist* pl) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::activePlaylistChanged, this,
                         [onPlaylistChanged](Playlist* pl) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::playlistRemoved, this,
                         [onPlaylistChanged](Playlist* pl) { onPlaylistChanged(pl); });
        QObject::connect(m_playlistHandler, &PlaylistHandler::playlistsPopulated, this,
                         &UpNextWidget::requestRebuild);
        QObject::connect(m_playlistHandler, &PlaylistHandler::playlistAdded, this,
                         [this](Playlist*) { requestRebuild(); });
    }
}

UpNextWidget::~UpNextWidget() = default;

QString UpNextWidget::name() const
{
    return u"Georgia Up Next"_s;
}

QString UpNextWidget::layoutName() const
{
    return u"GeorgiaUpNext"_s;
}

void UpNextWidget::requestRebuild()
{
    m_pendingRebuild = true;
    update();
}

// The page has no heading any more: the "Now playing" card sits at the ordinary panel margin, so the
// list starts right under it (or right at the margin when nothing is playing).
double UpNextWidget::rowHeight() const
{
    return m_theme->scale(52);
}

double UpNextWidget::rowsTop() const
{
    const double top = m_theme->scale(20);
    return m_hasCurrent ? top + m_theme->scale(76) + m_theme->scale(12) : top;
}

// Row thumbnail: the cover is fetched through fooyin's own CoverProvider (the same asynchronous
// thumbnail path PlaylistWidget and LibraryWidget use), cached by album, and scaled once. Until the
// request completes an empty pixmap is returned and the row paints the neutral stub.
QPixmap UpNextWidget::trackCover(const Track& track)
{
    const QString key = track.albumHash() + track.directory();
    if(const auto it = m_covers.constFind(key); it != m_covers.cend()) {
        return *it;
    }
    if(!m_coverRequests.contains(key)) {
        m_coverRequests.insert(key);
        const int artSize = m_theme->scaleI(40);
        // same idiom as PlaylistWidget::groupCover: ask for the thumbnail at the screen's pixel density,
        // so it is sharp on 125% / 150% Windows scaling
        const QSize size = QSize{artSize, artSize} * devicePixelRatioF();
        m_coverProvider->trackCoverThumbnailAsync(track, size).then(this, [this, key, size](const QPixmap& pix) {
            QPixmap scaled;
            if(!pix.isNull()) {
                // Fill the square cover box and crop the centre when painting (as the library grid does)
                const QSize target = pix.size().scaled(size, Qt::KeepAspectRatioByExpanding);
                scaled             = pix.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                scaled.setDevicePixelRatio(devicePixelRatioF());
            }
            m_covers.insert(key, scaled);
            update();
        });
    }
    return {};
}

int UpNextWidget::totalRows() const
{
    return static_cast<int>(m_rows.size());
}

double UpNextWidget::contentHeight() const
{
    const double rows = totalRows() * rowHeight();
    // A message under the rows (for example "Repeat track is on" after the queue) scrolls with them.
    const double message = m_message.isEmpty() || m_rows.empty() ? 0.0 : rowHeight();
    return rows + message;
}

double UpNextWidget::maxScroll() const
{
    const double viewH = static_cast<double>(height()) - rowsTop();
    return std::max(0.0, contentHeight() - std::max(0.0, viewH));
}

void UpNextWidget::setScroll(double value)
{
    const double clamped = std::clamp(value, 0.0, maxScroll());
    if(clamped != m_scroll) {
        m_scroll = clamped;
        update();
    }
}

// The page is rebuilt only when it is actually painted or clicked: a burst of playlist / queue
// signals between two frames collapses into one rebuild, and the 50 rows are never built twice.
void UpNextWidget::rebuild()
{
    m_pendingRebuild = false;
    m_rows.clear();
    m_message.clear();

    auto* player = m_theme->player();
    const bool playing = m_theme->isPlaying();
    m_hasCurrent       = playing && m_theme->track().isValid();
    m_currentTrack     = m_hasCurrent ? m_theme->track() : Track{};

    const auto mode = player->playMode();

    // The list may have shrunk (a track was removed, the queue was cleared): the old scroll offset
    // must not leave the page blank.
    const auto finish = [this]() {
        m_scroll   = std::clamp(m_scroll, 0.0, maxScroll());
        m_hoverRow = -1;
    };

    // Manual playback queue first: these tracks play before anything from the playlist. In the
    // queue-as-source mode the played items stay in the list before the cursor, so only the items
    // after it are still to come; in the other mode a queue track is removed as soon as it starts,
    // so every item left in the queue is a future track.
    const PlaybackQueue& queue = player->playbackQueue();
    const bool queueIsSource   = player->playbackQueueMode() == PlaybackQueueMode::QueueAsPlaybackSource;
    if(!queue.empty()) {
        const int start = queueIsSource ? std::max(0, queue.currentIndex() + 1) : 0;
        for(int i{start}; i < queue.trackCount() && static_cast<int>(m_rows.size()) < MaxUpcoming; ++i) {
            const PlaybackQueueItem* item = queue.item(i);
            if(!item || !item->track.isValid()) {
                continue;
            }
            m_rows.push_back(Row{item->track.track, nullptr, -1, item->id, true});
        }
        if(queueIsSource) {
            // the queue is the playback source: nothing from the playlist follows the queue
            finish();
            return;
        }
    }

    if(mode & Playlist::RepeatTrack) {
        m_message = tr("Repeat track is on");
        finish();
        return;
    }
    if(mode & Playlist::Random) {
        m_message = tr("Random playback: the next track is chosen at random");
        finish();
        return;
    }
    // Shuffle inside the current album (RepeatAlbum + ShuffleTracks) picks a track at random on each
    // transition, so the order is not known ahead even though the whole-list shuffle order is.
    if((mode & Playlist::RepeatAlbum) && (mode & Playlist::ShuffleTracks)) {
        m_message = tr("Shuffle within the album: the next track is chosen at random");
        finish();
        return;
    }
    if(!m_playlistHandler) {
        finish();
        return;
    }

    // The playlist that will continue playing, chosen the way fooyin's own "upcoming track" does
    // (PlayerControllerPrivate::resolveUpcomingTrack): the playlist the current track is linked to,
    // except when a manual queue track is playing without FollowPlaybackQueue - then the active
    // playlist continues.
    Playlist* playlist{nullptr};
    int anchor{-1};
    const PlaylistTrack current = player->currentPlaylistTrack();
    const bool followQueueRef   = !player->currentIsQueueTrack()
                               || m_theme->settings()->value<Settings::Core::FollowPlaybackQueue>();
    if(followQueueRef && current.isValid() && current.playlistId.isValid()) {
        playlist = m_playlistHandler->playlistById(current.playlistId);
        anchor   = current.indexInPlaylist;
    }
    if(!playlist) {
        playlist = m_playlistHandler->activePlaylist();
        anchor   = playlist ? playlist->currentTrackIndex() : -1;
    }
    if(!playlist || playlist->trackCount() <= 0 || anchor < 0) {
        // Nothing has been selected in that playlist yet: there is no "after the current track".
        finish();
        return;
    }

    // The order is the one fooyin will actually use: Playlist::nextIndexFrom(index, 1, mode) previews
    // the next track without changing the playlist's state, so walking it one step at a time follows
    // exactly the sequence Playlist::nextTrackChangeFrom() will play later. For shuffle the playlist
    // holds a concrete shuffled index order (PlaybackOrder::shuffledTrackIndexes), so the following
    // tracks are known in advance. Walking step by step (rather than asking for delta = 1, 2, ...)
    // matters for the album modes, where the next album starts at its first track.
    const int count = playlist->trackCount();
    const int maxRows = std::min(MaxUpcoming, count - 1);
    std::vector<int> seen;
    seen.reserve(static_cast<size_t>(maxRows) + 1);
    seen.push_back(anchor);
    int index        = anchor;
    for(int step{0}; static_cast<int>(m_rows.size()) < maxRows; ++step) {
        index = playlist->nextIndexFrom(index, 1, mode);
        if(index < 0 || index >= count) {
            // end of the playlist (or of the shuffled order) without a repeat mode
            break;
        }
        if(std::find(seen.cbegin(), seen.cend(), index) != seen.cend()) {
            // The order has come round to a track already listed: shuffle without a repeat, a repeat
            // playlist's full loop, or RepeatAlbum looping inside its album. Each upcoming track is
            // shown once, in the order it will play.
            break;
        }
        seen.push_back(index);
        const auto pt = playlist->playlistTrack(index);
        if(!pt) {
            continue;
        }
        m_rows.push_back(Row{pt->track, playlist, index, 0, false});
    }
    finish();
}

void UpNextWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    setScroll(m_scroll);
}

void UpNextWidget::showEvent(QShowEvent* event)
{
    FyWidget::showEvent(event);
    requestRebuild();
}

void UpNextWidget::wheelEvent(QWheelEvent* event)
{
    setScroll(m_scroll - event->angleDelta().y() / 120.0 * rowHeight() * 3.0);
    event->accept();
}

void UpNextWidget::leaveEvent(QEvent* event)
{
    if(m_hoverRow != -1) {
        m_hoverRow = -1;
        update();
    }
    FyWidget::leaveEvent(event);
}

void UpNextWidget::mouseMoveEvent(QMouseEvent* event)
{
    if(m_pendingRebuild) {
        rebuild();
    }
    const int row = rowAt(event->position());
    if(row != m_hoverRow) {
        m_hoverRow = row;
        update();
    }
    setCursor(row >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    FyWidget::mouseMoveEvent(event);
}

void UpNextWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if(event->button() != Qt::LeftButton) {
        FyWidget::mouseDoubleClickEvent(event);
        return;
    }
    if(m_pendingRebuild) {
        rebuild();
    }
    const int row = rowAt(event->position());
    if(row >= 0 && row < static_cast<int>(m_rows.size())) {
        playRow(m_rows[row]);
    }
}

int UpNextWidget::rowAt(const QPointF& pos) const
{
    if(m_rows.empty() || pos.y() < rowsTop()) {
        return -1;
    }
    const double y = pos.y() - rowsTop() + m_scroll;
    const int row  = static_cast<int>(std::floor(y / rowHeight()));
    if(row < 0 || row >= static_cast<int>(m_rows.size())) {
        return -1;
    }
    return row;
}

void UpNextWidget::playRow(const Row& row)
{
    auto* player = m_theme->player();
    if(row.fromQueue && row.queueItemId != 0) {
        player->playQueueItem(row.queueItemId);
        return;
    }
    if(row.playlist && row.playlistIndex >= 0 && row.playlistIndex < row.playlist->trackCount()) {
        // The same call PlaylistWidget::playIndex() makes on a double click.
        row.playlist->changeCurrentIndex(row.playlistIndex);
        player->startPlayback(row.playlist);
    }
}

void UpNextWidget::paintEvent(QPaintEvent* /*event*/)
{
    if(m_pendingRebuild) {
        rebuild();
    }

    QPainter p{this};
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    m_theme->backdrop()->paint(p, this);

    const QColor accent   = m_theme->compactAccent();
    const double margin   = m_theme->scale(20);
    const double contentW = std::max(0.0, static_cast<double>(width()) - margin * 2);

    // * Now playing: the current track, accented, with a side marker. There is no heading above it,
    // * so the card starts at the ordinary panel margin. * //
    const double rowsTopPx = rowsTop();
    if(m_hasCurrent) {
        const double npTop  = margin;
        const double npH    = m_theme->scale(76);
        const QRectF npRect{margin, npTop, contentW, npH};

        p.setPen(Qt::NoPen);
        p.setBrush(Glass::rowAccent(accent));
        p.drawRect(npRect);
        p.setBrush(accent);
        p.drawRect(QRectF{npRect.x(), npRect.y(), m_theme->scale(4), npRect.height()});

        const double textX = npRect.x() + m_theme->scale(16);
        const double durW  = m_theme->scale(60);
        const double textW = std::max(0.0, npRect.width() - m_theme->scale(16) - durW - m_theme->scale(12));

        const QFont captionFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(11, 12, 12));
        const QFont titleFont   = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, m_theme->hdQhd4k(16, 17, 18));
        const QFont artistFont  = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(13, 14, 14));
        const double capH       = QFontMetricsF{captionFont}.height();
        const double titleH     = QFontMetricsF{titleFont}.height();

        const Track& t      = m_currentTrack;
        const QString title = t.effectiveTitle();
        const QString artist = t.artists().isEmpty() ? t.effectiveAlbumArtist() : t.artists().join(u", "_s);

        p.setFont(captionFont);
        p.setPen(Glass::mutedText());
        p.drawText(QRectF{textX, npRect.y() + m_theme->scale(10), textW, capH}, Qt::AlignLeft | Qt::AlignVCenter,
                   tr("Now playing"));

        p.setFont(titleFont);
        p.setPen(Glass::text());
        const double titleY = npRect.y() + m_theme->scale(10) + capH + m_theme->scale(2);
        p.drawText(QRectF{textX, titleY, textW, titleH}, Qt::AlignLeft | Qt::AlignVCenter,
                   QFontMetricsF{titleFont}.elidedText(title, Qt::ElideRight, textW));

        p.setFont(artistFont);
        p.setPen(Glass::secondaryText());
        const double artistY = titleY + titleH - m_theme->scale(1);
        p.drawText(QRectF{textX, artistY, textW, QFontMetricsF{artistFont}.height()}, Qt::AlignLeft | Qt::AlignVCenter,
                   QFontMetricsF{artistFont}.elidedText(artist, Qt::ElideRight, textW));

        if(t.duration() > 0) {
            const QFont durFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 13, 13));
            p.setFont(durFont);
            p.setPen(Glass::mutedText());
            p.drawText(QRectF{npRect.right() - durW - m_theme->scale(12), npRect.y(), durW, npRect.height()},
                       Qt::AlignRight | Qt::AlignVCenter, formatDuration(t.duration()));
        }
    }

    // * The upcoming rows * //
    const QRectF listRect{margin, rowsTopPx, contentW, std::max(0.0, static_cast<double>(height()) - rowsTopPx)};
    p.save();
    p.setClipRect(listRect);

    if(m_rows.empty()) {
        // "Nothing up next" (or the repeat-track / random message) is centred in the free space
        const QString text = m_message.isEmpty() ? tr("Nothing up next") : m_message;
        const QFont msgFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(14, 15, 16));
        p.setFont(msgFont);
        p.setPen(Glass::mutedText());
        p.drawText(listRect, Qt::AlignCenter, text);
        p.restore();
        return;
    }

    const double rh        = rowHeight();
    const QFont titleFont  = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(16, 17, 18));
    const QFont artistFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(13, 14, 14));
    const QFont durFont    = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 13, 13));
    const QFontMetricsF titleFm{titleFont};
    const QFontMetricsF artistFm{artistFont};
    const QFontMetricsF durFm{durFont};

    // The cover takes the place the "+1, +2, ..." offset used to have. A missing cover is painted as a
    // neutral grey stub of the same size, so the text column never shifts.
    const double coverSize = m_theme->scale(40);
    const double coverGap  = m_theme->scale(14);
    const double coverRadius = m_theme->scale(5);
    // Queue rows carry a small "Queue" badge before the duration; plain playlist rows do not.
    const double queueW   = m_theme->scale(54);
    const double durW     = m_theme->scale(60);
    const double badgeGap = m_theme->scale(12);
    const double textX    = margin + coverSize + coverGap;
    const double maxTextW = std::max(0.0, contentW - coverSize - coverGap - durW - badgeGap);

    const int first = std::max(0, static_cast<int>(std::floor(m_scroll / rh)));
    for(int i{first}; i < static_cast<int>(m_rows.size()); ++i) {
        const double y = rowsTopPx + i * rh - m_scroll;
        if(y > static_cast<double>(height())) {
            break;
        }
        const Row& row     = m_rows[static_cast<size_t>(i)];
        const bool hovered = i == m_hoverRow;
        const QRectF rowRect{margin, y, contentW, rh};

        if(hovered) {
            p.setPen(Qt::NoPen);
            p.setBrush(Glass::hover());
            p.drawRect(rowRect);
        }

        // Track cover in place of the old "+1, +2, ..." offset; a grey stub of the same box until the
        // cover arrives, so the title/artist column never shifts.
        const QRectF coverRect{margin, y + (rh - coverSize) / 2.0, coverSize, coverSize};
        const QPixmap cover = trackCover(row.track);
        QPainterPath coverClip;
        coverClip.addRoundedRect(coverRect, coverRadius, coverRadius);
        p.save();
        p.setClipPath(coverClip);
        p.fillRect(coverRect, QColor{120, 124, 130});
        if(!cover.isNull()) {
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            // Centre crop of the square thumbnail (the pixmap is already scaled to cover the box)
            const double side = std::min(cover.width(), cover.height());
            const QRectF source{(cover.width() - side) / 2.0, (cover.height() - side) / 2.0, side, side};
            p.drawPixmap(coverRect, cover, source);
        }
        p.restore();
        // Hairline around the cover, so the stub and light covers keep their edge on the backdrop.
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen{Glass::line(), 1.0});
        p.drawRoundedRect(coverRect.adjusted(0.5, 0.5, -0.5, -0.5), coverRadius, coverRadius);

        const Track& t       = row.track;
        const QString title  = t.effectiveTitle();
        const QString artist = t.artists().isEmpty() ? t.effectiveAlbumArtist() : t.artists().join(u", "_s);
        const double textW   = row.fromQueue ? std::max(0.0, maxTextW - queueW - badgeGap) : maxTextW;

        p.setFont(titleFont);
        p.setPen(Glass::text());
        p.drawText(QRectF{textX, y + m_theme->scale(7), textW, titleFm.height()}, Qt::AlignLeft | Qt::AlignVCenter,
                   titleFm.elidedText(title, Qt::ElideRight, textW));

        p.setFont(artistFont);
        p.setPen(Glass::mutedText());
        p.drawText(QRectF{textX, y + m_theme->scale(7) + titleFm.height() - m_theme->scale(1), textW,
                          artistFm.height()},
                   Qt::AlignLeft | Qt::AlignVCenter, artistFm.elidedText(artist, Qt::ElideRight, textW));

        if(row.fromQueue) {
            // Manual playback queue: a small muted badge marks the tracks that play before the list
            const QFont badgeFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(10, 11, 11));
            p.setFont(badgeFont);
            p.setPen(Glass::mutedText());
            p.drawText(QRectF{margin + contentW - durW - badgeGap - queueW, y, queueW, rh},
                       Qt::AlignRight | Qt::AlignVCenter, tr("Queue"));
        }

        if(t.duration() > 0) {
            p.setFont(durFont);
            p.setPen(Glass::secondaryText());
            p.drawText(QRectF{margin + contentW - durW - m_theme->scale(12), y, durW, rh},
                       Qt::AlignRight | Qt::AlignVCenter, durFm.elidedText(formatDuration(t.duration()), Qt::ElideRight, durW));
        }
    }

    // A message under the rows (repeat track with a non-empty queue, random playback) scrolls with them.
    if(!m_message.isEmpty()) {
        const double y = rowsTopPx + m_rows.size() * rh - m_scroll;
        const QFont msgFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(14, 15, 16));
        p.setFont(msgFont);
        p.setPen(Glass::mutedText());
        p.drawText(QRectF{margin, y, contentW, rh}, Qt::AlignCenter, m_message);
    }
    p.restore();

    // * Thin scrollbar, drawn like LibraryWidget::drawScrollbar() * //
    const double viewH = listRect.height();
    const double total = contentHeight();
    if(total > viewH && viewH > 0) {
        const double thumbH = std::max(m_theme->scale(24), viewH * viewH / total);
        const double travel = viewH - thumbH;
        const double thumbY = rowsTopPx + (travel > 0 ? travel * std::clamp(m_scroll / std::max(1.0, total - viewH), 0.0, 1.0) : 0.0);
        const double w      = m_theme->scale(6);
        const double x      = width() - m_theme->scale(2) - w;
        p.setPen(Qt::NoPen);
        p.setBrush(Glass::scrollbar());
        p.drawRoundedRect(QRectF{x, thumbY, w, thumbH}, w / 2.0, w / 2.0);
    }
}
} // namespace Fooyin::Georgia
