#include "playlistwidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"
#include "glassstyle.h"

#include <core/player/playercontroller.h>
#include <core/playlist/playlist.h>
#include <core/playlist/playlisthandler.h>
#include <gui/coverprovider.h>
#include <gui/guiconstants.h>
#include <gui/playlist/currentplaylistcontroller.h>
#include <gui/playlist/playlistinteractor.h>
#include <gui/trackmimedata.h>
#include <gui/trackselectioncontroller.h>
#include <utils/actions/widgetcontext.h>

#include <QCollator>
#include <QColor>
#include <QContextMenuEvent>
#include <QFont>
#include <QFontMetricsF>
#include <QJsonObject>
#include <QApplication>
#include <QDragEnterEvent>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QToolTip>
#include <QMimeData>
#include <QMenu>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QRegularExpression>
#include <QSize>
#include <QTimer>
#include <QTimerEvent>
#include <QVariant>

#include <random>

using namespace Qt::StringLiterals;

namespace {
const QString SymPlay{u"▶︎"_s};
const QString SymPause{u"⏸︎"_s};
const QString SymStarFull{u"●"_s};

constexpr int HoverInStep  = 40;
constexpr int HoverOutStep = 15;

// GDI+ MeasureString/DrawString pad 1/6 em on both sides of the text.
double gdipPad(const QFont& font)
{
    return font.pixelSize() / 6.0;
}

double gdipWidth(const QFont& font, const QString& text)
{
    return QFontMetricsF{font}.horizontalAdvance(text) + 2 * gdipPad(font);
}

// utils.FormatDuration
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

// [%length%]
QString formatLength(uint64_t ms)
{
    return formatDuration(ms);
}

// Georgia groups by %album artist%%album%. Without an album artist tag foobar falls back to the
// track artist, which splits albums with "feat." tracks; group those by album + folder instead.
QString groupKey(const Fooyin::Track& t)
{
    const QString album = t.album();
    if(album.isEmpty()) {
        return u"dir|"_s + t.directory();
    }
    if(!t.albumArtists().isEmpty()) {
        return u"aa|"_s + t.albumArtists().join(u","_s) + u"|"_s + album;
    }
    return u"dir|"_s + t.directory() + u"|"_s + album;
}

// Strips "feat. X" / "ft. X" / "featuring X" / "(feat. X)" from an artist string
QString stripFeaturing(const QString& artist)
{
    static const QRegularExpression feat{
        uR"(\s*[\(\[]?\s*\b(feat\.?|ft\.?|featuring)\s.*$)"_s, QRegularExpression::CaseInsensitiveOption};
    QString stripped = artist;
    stripped.remove(feat);
    stripped = stripped.trimmed();
    return stripped.isEmpty() ? artist : stripped;
}

QString groupArtist(const Fooyin::Track& t)
{
    if(!t.albumArtists().isEmpty()) {
        return t.albumArtists().join(u", "_s);
    }
    return stripFeaturing(t.effectiveAlbumArtist());
}

// grTF.year
QString groupYear(const Fooyin::Track& t)
{
    return t.year() > 0 ? QString::number(t.year()) : QString{};
}

// getGroupInfoMetaCodec + sample
QString groupCodec(const Fooyin::Track& t)
{
    const QString ext = t.extension().toUpper();
    QString codec     = (ext == "AIFF"_L1 || ext == "WAV"_L1) ? ext : t.codec();
    if(codec.isEmpty()) {
        codec = t.extension();
    }
    if(t.encoding().compare("lossy"_L1, Qt::CaseInsensitive) == 0) {
        if(t.codecProfile() == "CBR"_L1 && t.bitrate() > 0) {
            codec += u"-%1 kbps"_s.arg(t.bitrate());
        }
        else if(!t.codecProfile().isEmpty()) {
            codec += u"-"_s + t.codecProfile();
        }
    }
    const bool showSample = t.bitDepth() > 16 || t.sampleRate() > 44100;
    if(showSample) {
        codec += u" "_s;
        if(t.bitDepth() > 0) {
            codec += u"%1bit/"_s.arg(t.bitDepth());
        }
        codec += QString::number(t.sampleRate() / 1000.0) + u"khz"_s;
    }
    return codec;
}

QString groupLabel(const Fooyin::Track& t)
{
    QStringList labels = t.metaValues(u"LABEL"_s);
    if(labels.isEmpty()) {
        labels = t.metaValues(u"PUBLISHER"_s);
    }
    return labels.join(u" • "_s);
}
} // namespace

namespace Fooyin::Georgia {
PlaylistWidget::PlaylistWidget(GeorgiaTheme* theme, PlaylistHandler* playlistHandler,
                               CurrentPlaylistController* playlistController,
                               TrackSelectionController* selectionController, CoverRepository* coverRepository,
                               PlaylistInteractor* interactor, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
    , m_playlistHandler{playlistHandler}
    , m_playlistController{playlistController}
    , m_selectionController{selectionController}
    , m_coverProvider{new CoverProvider(coverRepository, this)}
    , m_interactor{interactor}
    , m_context{new WidgetContext(this, Context{Id{"Georgia.Playlist"}.append(id())}, this)}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAcceptDrops(true);
    setMinimumSize(200, 100);
    m_coverProvider->setUsePlaceholder(false);

    m_scrollAnim = new QVariantAnimation(this);
    m_scrollAnim->setDuration(300);
    m_scrollAnim->setEasingCurve(QEasingCurve::OutCubic); // PlaylistScrollbar.easeOut: 1 - (1 - x)^3
    QObject::connect(m_scrollAnim, &QVariantAnimation::valueChanged, this,
                     [this](const QVariant& value) { setScroll(value.toInt()); });

    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, qOverload<>(&QWidget::update));
    // compact layout: the panel paints the shared blurred backdrop, which crossfades on a track
    // change, and the row colours follow the accent
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, [this]() {
        update();
        scrollToPlaying();
    });
    QObject::connect(m_theme->player(), &PlayerController::playStateChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_playlistController, &CurrentPlaylistController::currentPlaylistChanged, this, [this]() {
        m_selected.clear();
        m_focus  = -1;
        m_anchor = -1;
        m_scroll = 0;
        rebuild();
    });

    const auto onPlaylistChange = [this](Playlist* changed) {
        if(changed == playlist()) {
            rebuild();
        }
    };
    QObject::connect(m_playlistHandler, &PlaylistHandler::tracksAdded, this,
                     [onPlaylistChange](Playlist* pl, const TrackList&, int) { onPlaylistChange(pl); });
    QObject::connect(m_playlistHandler, &PlaylistHandler::tracksRemoved, this,
                     [this, onPlaylistChange](Playlist* pl, const std::vector<int>&) {
                         m_selected.clear();
                         onPlaylistChange(pl);
                     });
    // in-place edits (sort, drag & drop, external reorders) arrive as patched/changed
    QObject::connect(m_playlistHandler, &PlaylistHandler::tracksPatched, this,
                     [onPlaylistChange](Playlist* pl, const auto&...) { onPlaylistChange(pl); });
    QObject::connect(m_playlistHandler, &PlaylistHandler::tracksChanged, this,
                     [onPlaylistChange](Playlist* pl, const auto&...) { onPlaylistChange(pl); });
    QObject::connect(m_playlistHandler, &PlaylistHandler::tracksUpdated, this,
                     [onPlaylistChange](Playlist* pl, const std::vector<int>&) { onPlaylistChange(pl); });
    QObject::connect(m_playlistHandler, &PlaylistHandler::playlistUpdated, this, onPlaylistChange);
    QObject::connect(m_playlistHandler, &PlaylistHandler::playlistRenamed, this, qOverload<>(&QWidget::update));
    QObject::connect(m_playlistHandler, &PlaylistHandler::playlistsPopulated, this, &PlaylistWidget::rebuild);
    QObject::connect(m_playlistHandler, &PlaylistHandler::playlistAdded, this, &PlaylistWidget::rebuild);
    QObject::connect(m_playlistHandler, &PlaylistHandler::playlistRemoved, this, &PlaylistWidget::rebuild);
    QObject::connect(m_playlistHandler, &PlaylistHandler::activePlaylistChanged, this, &PlaylistWidget::rebuild);
    QObject::connect(m_coverProvider, &CoverProvider::coverAdded, this, [this](const Track& track) {
        m_covers.remove(groupKey(track));
        m_coverRequests.erase(groupKey(track));
        update();
    });

    rebuild();

#ifdef GEORGIA_DEV_HOOKS // headless test hooks (cmake -DGEORGIA_DEV_HOOKS=ON)
    if(const QString jump = qEnvironmentVariable("GEORGIA_TEST_JUMP"); !jump.isEmpty()) { // development aid
        QTimer::singleShot(5500, this, [this, jump]() {
            m_jumpText = jump;
            jumpSearch(jump);
            m_jumpTimer.start(5000, this);
            update();
        });
    }
    if(qEnvironmentVariableIsSet("GEORGIA_TEST_DROP")) { // development aid: move the first track to the end
        QTimer::singleShot(3000, this, [this]() {
            if(Playlist* pl = playlist(); pl && pl->trackCount() > 1) {
                selectIndexes({0});
                m_dragging  = true;
                m_dropIndex = pl->trackCount();
                finishDrop();
            }
        });
    }
#endif
}

PlaylistWidget::~PlaylistWidget() = default;

QString PlaylistWidget::name() const
{
    return u"Georgia Playlist"_s;
}

QString PlaylistWidget::layoutName() const
{
    return u"GeorgiaPlaylist"_s;
}

void PlaylistWidget::saveLayoutData(QJsonObject& layout)
{
    if(m_playlistDbId >= 0) {
        layout["PlaylistDbId"_L1] = m_playlistDbId;
    }
}

void PlaylistWidget::loadLayoutData(const QJsonObject& layout)
{
    m_playlistDbId = layout.value("PlaylistDbId"_L1).toInt(-1);
    rebuild();
}

void PlaylistWidget::setPlaylist(Playlist* pl, bool recordHistory)
{
    if(!pl) {
        return;
    }
    if(recordHistory) {
        if(Playlist* current = playlist(); current && current != pl) {
            if(m_history.empty()) {
                m_history.push_back(current->dbId());
                m_historyPos = 0;
            }
            m_history.resize(m_historyPos + 1);
            m_history.push_back(pl->dbId());
            m_historyPos = static_cast<int>(m_history.size()) - 1;
        }
    }
    m_playlistDbId = pl->dbId();
    m_selected.clear();
    m_focus  = -1;
    m_anchor = -1;
    m_scroll = 0;
    rebuild();
    scrollToPlaying();
}

// PlaylistManager button: switch playlist, create one, sort
void PlaylistWidget::showPlaylistMenu(const QPoint& globalPos)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    Playlist* shown = playlist();
    for(Playlist* pl : m_playlistHandler->playlists()) {
        if(!pl || pl->isTemporary()) {
            continue;
        }
        auto* action = menu->addAction(pl->name());
        action->setCheckable(true);
        action->setChecked(pl == shown);
        QObject::connect(action, &QAction::triggered, this, [this, dbId = pl->dbId()]() {
            setPlaylist(m_playlistHandler->playlistByDbId(dbId));
        });
    }
    menu->addSeparator();
    QObject::connect(menu->addAction(tr("New playlist")), &QAction::triggered, this, [this]() {
        setPlaylist(m_playlistHandler->createEmptyPlaylist());
    });
    menu->addSeparator();
    addSortMenu(menu);
    menu->popup(globalPos);
}

void PlaylistWidget::addSortMenu(QMenu* menu)
{
    Playlist* pl = playlist();
    QMenu* sortMenu = menu->addMenu(tr("Sort"));
    sortMenu->setEnabled(pl && pl->trackCount() > 1 && !pl->isLocked());
    const auto add = [this, sortMenu](const QString& text, SortBy by) {
        QObject::connect(sortMenu->addAction(text), &QAction::triggered, this, [this, by]() { sortPlaylist(by); });
    };
    add(tr("By album artist / date / album / track"), SortBy::AlbumArtistDateAlbum);
    add(tr("By artist"), SortBy::Artist);
    add(tr("By album"), SortBy::Album);
    add(tr("By title"), SortBy::Title);
    add(tr("By track number"), SortBy::TrackNumber);
    add(tr("By date"), SortBy::Date);
    add(tr("By genre"), SortBy::Genre);
    add(tr("By file path"), SortBy::Path);
    sortMenu->addSeparator();
    add(tr("Randomise"), SortBy::Random);
    add(tr("Reverse"), SortBy::Reverse);
}

void PlaylistWidget::sortPlaylist(SortBy by)
{
    Playlist* pl = playlist();
    if(!pl || pl->isLocked()) {
        return;
    }

    PlaylistTrackList tracks;
    for(int i{0}; i < pl->trackCount(); ++i) {
        if(auto pt = pl->playlistTrack(i)) {
            tracks.push_back(*pt);
        }
    }

    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    const auto num = [](const QString& s) { return s.toInt(); };
    const auto keyOf = [&](const Track& t) -> QStringList {
        switch(by) {
            case SortBy::AlbumArtistDateAlbum:
                return {t.effectiveAlbumArtist(), t.date(), t.album(), t.discNumber(), t.trackNumber(), t.filepath()};
            case SortBy::Artist:
                return {t.artist(), t.album(), t.discNumber(), t.trackNumber()};
            case SortBy::Album:
                return {t.album(), t.discNumber(), t.trackNumber()};
            case SortBy::Title:
                return {t.effectiveTitle()};
            case SortBy::TrackNumber:
                return {t.discNumber(), t.trackNumber()};
            case SortBy::Date:
                return {t.date(), t.album(), t.discNumber(), t.trackNumber()};
            case SortBy::Genre:
                return {t.genre(), t.effectiveAlbumArtist(), t.album(), t.trackNumber()};
            case SortBy::Path:
            default:
                return {t.filepath()};
        }
    };
    Q_UNUSED(num)

    if(by == SortBy::Reverse) {
        std::ranges::reverse(tracks);
    }
    else if(by == SortBy::Random) {
        std::ranges::shuffle(tracks, std::mt19937{std::random_device{}()});
    }
    else {
        std::ranges::stable_sort(tracks, [&](const PlaylistTrack& a, const PlaylistTrack& b) {
            const QStringList ka = keyOf(a.track);
            const QStringList kb = keyOf(b.track);
            for(qsizetype i{0}; i < ka.size(); ++i) {
                if(const int c = collator.compare(ka[i], kb[i]); c != 0) {
                    return c < 0;
                }
            }
            return false;
        });
    }

    m_selected.clear();
    m_playlistHandler->replacePlaylistTracks(pl->id(), tracks);
}

Playlist* PlaylistWidget::playlist() const
{
    if(m_playlistDbId >= 0) {
        if(Playlist* chosen = m_playlistHandler->playlistByDbId(m_playlistDbId)) {
            return chosen;
        }
    }
    // The "current" playlist is set by fooyin's playlist tabs/widgets; without them fall back to the
    // active (playing) playlist, then to the first one.
    if(Playlist* current = m_playlistController->currentPlaylist()) {
        return current;
    }
    if(Playlist* active = m_playlistHandler->activePlaylist()) {
        return active;
    }
    return m_playlistHandler->playlistByIndex(0);
}

// plSet.row_h = round(playlistFontSize * 1.667), scaled
int PlaylistWidget::rowHeight() const
{
    return m_theme->scaleI(std::round(m_theme->hdQhd4k(12, 14, 14) * 1.667));
}

// header_h_in_rows (4, +1 when the fonts would not fit)
int PlaylistWidget::headerHeight() const
{
    const double headerFont = m_theme->hdQhd4k(15, 17, 17);
    const double rowFont    = m_theme->hdQhd4k(12, 14, 14);
    const double rowH       = std::round(rowFont * 1.667);
    int rows                = 4;
    if(headerFont * 2 + 3 + rowFont > rows * rowH * 0.6) {
        ++rows;
    }
    return rowHeight() * rows;
}

int PlaylistWidget::plmanHeight() const
{
    return rowHeight() + m_theme->scaleI(4);
}

QRect PlaylistWidget::listRect() const
{
    return rect().adjusted(0, plmanHeight(), 0, 0);
}

int PlaylistWidget::maxScroll() const
{
    return std::max(0, m_contentHeight - listRect().height());
}

void PlaylistWidget::scrollTo(int value)
{
    m_scrollTarget = std::clamp(value, 0, maxScroll());
    m_scrollAnim->stop();
    m_scrollAnim->setStartValue(m_scroll);
    m_scrollAnim->setEndValue(m_scrollTarget);
    m_scrollAnim->start();
}

void PlaylistWidget::setScroll(int value)
{
    const int clamped = std::clamp(value, 0, maxScroll());
    if(clamped != m_scroll) {
        m_scroll = clamped;
        update();
    }
}

bool PlaylistWidget::isPlayingIndex(int index) const
{
    Playlist* pl = playlist();
    if(!pl || !m_theme->isPlaying()) {
        return false;
    }
    const PlaylistTrack current = m_theme->player()->currentPlaylistTrack();
    return current.playlistId == pl->id() && current.indexInPlaylist == index;
}

bool PlaylistWidget::groupIsPlaying(int group) const
{
    const Group& g = m_groups[group];
    for(int i{g.first}; i < g.first + g.count; ++i) {
        if(isPlayingIndex(i)) {
            return true;
        }
    }
    return false;
}

void PlaylistWidget::rebuild()
{
    m_groups.clear();
    m_items.clear();

    Playlist* pl = playlist();
    if(pl) {
        const TrackList& tracks = pl->tracks();
        QString lastKey;
        for(int i{0}; i < static_cast<int>(tracks.size()); ++i) {
            const Track& t    = tracks[i];
            const QString key = groupKey(t);
            if(m_groups.empty() || key != lastKey) {
                m_groups.push_back({i, 0, 0});
                lastKey = key;
            }
            ++m_groups.back().count;
            m_groups.back().duration += t.duration();
        }
    }
    updateGeometry();

    std::erase_if(m_selected, [count = pl ? pl->trackCount() : 0](int i) { return i >= count; });
    update();
}

void PlaylistWidget::updateGeometry()
{
    m_items.clear();
    const int rowH    = rowHeight();
    const int headerH = headerHeight();
    Playlist* pl      = playlist();
    int y{0};
    for(int g{0}; g < static_cast<int>(m_groups.size()); ++g) {
        const Group& group = m_groups[g];
        m_items.push_back({true, g, group.first, 0, y, headerH});
        y += headerH;

        // PlaylistDiscHeader: "Disc N[ — subtitle]" when the album has more than one disc
        // ($ifgreater(%totaldiscs%,1,...)); a missing TOTALDISCS falls back to the highest disc number.
        int discs{0};
        if(pl) {
            for(int i{group.first}; i < group.first + group.count; ++i) {
                if(const auto t = pl->track(i)) {
                    discs = std::max({discs, t->discTotal().toInt(), t->discNumber().toInt()});
                }
            }
        }
        const auto discTitleOf = [](const Track& t) {
            const QString subtitle = t.metaValue(u"DISCSUBTITLE"_s);
            QString title          = u"Disc %1"_s.arg(t.discNumber().isEmpty() ? u"1"_s : t.discNumber());
            if(!subtitle.isEmpty()) {
                title += u" \u2014 "_s + subtitle;
            }
            return title;
        };

        int inGroup{0};
        int discItem{-1};
        QString currentDisc;
        for(int i{0}; i < group.count; ++i) {
            const int index = group.first + i;
            if(discs > 1 && pl) {
                if(const auto t = pl->track(index)) {
                    const QString title = discTitleOf(*t);
                    if(discItem < 0 || title != currentDisc) {
                        currentDisc = title;
                        Item disc{false, g, index, 0, y, rowH};
                        disc.disc      = true;
                        disc.discTitle = title;
                        m_items.push_back(disc);
                        discItem = static_cast<int>(m_items.size()) - 1;
                        y += rowH;
                        inGroup = 0;
                    }
                    ++m_items[discItem].discCount;
                }
            }
            m_items.push_back({false, g, index, inGroup++, y, rowH});
            y += rowH;
        }
    }
    m_contentHeight = y;
    m_scroll        = std::clamp(m_scroll, 0, maxScroll());
}

void PlaylistWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    updateGeometry();
}

int PlaylistWidget::itemAt(const QPoint& pos) const
{
    const QRect list = listRect();
    if(!list.contains(pos)) {
        return -1;
    }
    const int y = pos.y() - list.top() + m_scroll;
    const auto it
        = std::ranges::upper_bound(m_items, y, std::less{}, [](const Item& item) { return item.y; });
    if(it == m_items.begin()) {
        return -1;
    }
    const auto idx = static_cast<int>(std::distance(m_items.begin(), it) - 1);
    return y < m_items[idx].y + m_items[idx].h ? idx : -1;
}

bool PlaylistWidget::scrollbarVisible() const
{
    // playlistAutoHideScrollbar: only while hovering or dragging
    return m_contentHeight > listRect().height() && (m_scrollbarHover || m_scrollDrag || underMouse());
}

QRectF PlaylistWidget::scrollbarThumb() const
{
    const QRect list   = listRect();
    const double sbW   = m_theme->scale(12);
    const double ratio = static_cast<double>(list.height()) / std::max(1, m_contentHeight);
    const double thumbH = std::max(m_theme->scale(20), list.height() * ratio);
    const double range  = list.height() - thumbH;
    const double pos    = maxScroll() > 0 ? range * m_scroll / maxScroll() : 0;
    return {width() - sbW, list.top() + pos, sbW, thumbH};
}

QPixmap PlaylistWidget::groupCover(int group)
{
    Playlist* pl = playlist();
    if(!pl) {
        return {};
    }
    const auto track = pl->track(m_groups[group].first);
    if(!track) {
        return {};
    }
    const QString key = groupKey(*track);
    if(const auto it = m_covers.constFind(key); it != m_covers.cend()) {
        return *it;
    }
    if(!m_coverRequests.contains(key)) {
        m_coverRequests.insert(key);
        const int artMax = headerHeight() - m_theme->scaleI(16);
        const QSize size = QSize{artMax, artMax} * devicePixelRatioF();
        m_coverProvider->trackCoverThumbnailAsync(*track, size).then(this, [this, key, artMax](const QPixmap& pix) {
            QPixmap scaled;
            if(!pix.isNull()) {
                // assign_art: fit the longer side to art_max_size
                const QSize target = pix.size().scaled(QSize{artMax, artMax} * devicePixelRatioF(), Qt::KeepAspectRatio);
                scaled             = pix.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                scaled.setDevicePixelRatio(devicePixelRatioF());
            }
            m_covers.insert(key, scaled);
            update();
        });
    }
    return {};
}

void PlaylistWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p{this};
    p.setRenderHint(QPainter::TextAntialiasing);
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    // Compact layout: the same blurred cover as Library, Lyrics and the other panels, no solid fill.
    if(compact) {
        m_theme->backdrop()->paint(p, this);
    }
    else {
        p.fillRect(rect(), pal.p(u"bg"_s));
    }

    const QRect list = listRect();
    p.save();
    p.setClipRect(list);
    for(const Item& item : m_items) {
        const int y = list.top() + item.y - m_scroll;
        if(y + item.h < list.top()) {
            continue;
        }
        if(y > list.bottom()) {
            break;
        }
        if(item.header) {
            drawHeader(p, item, y);
        }
        else if(item.disc) {
            drawDiscHeader(p, item, y);
        }
        else {
            drawRow(p, item, y);
        }
    }
    // drop line (row_drag_line / row_drag_line_reached), 2px
    if((m_dragging || m_externalDrag) && m_dropLineY >= 0) {
        const int y = list.top() + m_dropLineY - m_scroll;
        p.fillRect(QRect{0, y - 1, width(), 2},
                   compact ? m_theme->compactAccent()
                           : (m_dropBoundary ? pal.p(u"row_drag_line_reached"_s) : pal.p(u"row_drag_line"_s)));
    }
    p.restore();

    drawPlman(p);
    drawScrollbar(p);

    // JumpSearch box
    if(!m_jumpText.isEmpty()) {
        const QFont font = m_theme->helvetica(u"65 Medium"_s, m_theme->hdQhd4k(24, 26, 26));
        const QFontMetricsF fm{font};
        const double w = std::max(fm.horizontalAdvance(m_jumpText) + m_theme->scale(60), m_theme->scale(120));
        const double h = fm.height() + m_theme->scale(30);
        const QRectF box{(width() - w) / 2, (height() - h) / 2, w, h};
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(pal.g(u"popupBg"_s, pal.p(u"header_nowplaying_bg"_s)));
        p.drawRoundedRect(box, m_theme->scale(6), m_theme->scale(6));
        p.setFont(font);
        p.setPen(m_jumpFound ? pal.g(u"popupText"_s, pal.p(u"row_title_playing"_s)) : QColor{220, 60, 60});
        p.drawText(box, Qt::AlignCenter, m_jumpText);
    }

    // Middle shadow next to the album art is drawn by the art panel; Georgia's top/bottom
    // panel shadows are drawn by the top menu and lower bar.
}

void PlaylistWidget::drawPlman(QPainter& p)
{
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    const int h        = rowHeight();
    const QRect band{0, 0, width(), plmanHeight()};
    p.fillRect(band, compact ? Glass::hover() : pal.p(u"plman_bg"_s, pal.p(u"bg"_s)));
    if(m_plmanAlpha <= 0) {
        return; // autoHidePlman
    }

    Playlist* pl = playlist();
    if(!pl) {
        return;
    }
    uint64_t total{0};
    for(const auto& g : m_groups) {
        total += g.duration;
    }
    const int count = pl->trackCount();
    QString text    = pl->name();
    if(count > 0) {
        text += u": %1 %2"_s.arg(count).arg(count > 1 ? u"tracks"_s : u"track"_s);
    }
    if(total > 0) {
        text += u", Length: "_s + formatDuration(total);
    }

    const QFont font = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14));
    QColor colour    = compact ? Glass::secondaryText() : pal.p(u"plman_text_hovered"_s);
    colour.setAlphaF(colour.alphaF() * m_plmanAlpha / 255.0);
    p.setFont(font);
    p.setPen(colour);
    p.drawText(QRectF{0, 0, static_cast<double>(width()), static_cast<double>(h)}, Qt::AlignCenter,
               QFontMetricsF{font}.elidedText(text, Qt::ElideRight, width() - m_theme->scale(40)));

    // PlaylistHistory back/forward (RebornSymbols.ArrowLeft/ArrowRight)
    if(m_history.size() > 1) {
        p.setFont(m_theme->symbols(m_theme->hdQhd4k(15, 17, 17)));
        for(const bool forward : {false, true}) {
            const bool enabled = forward ? m_historyPos < static_cast<int>(m_history.size()) - 1 : m_historyPos > 0;
            QColor c           = colour;
            c.setAlphaF(c.alphaF() * (enabled ? 1.0F : 0.35F));
            p.setPen(c);
            p.drawText(historyButton(forward), Qt::AlignCenter, QString{QChar{forward ? 0xE00F : 0xE00E}});
        }
    }
}

QRectF PlaylistWidget::historyButton(bool forward) const
{
    const double size = m_theme->scale(22);
    const double y    = (rowHeight() - size) / 2;
    return forward ? QRectF{width() - size - m_theme->scale(14), y, size, size} : QRectF{m_theme->scale(14), y, size, size};
}

void PlaylistWidget::jumpSearch(const QString& text)
{
    Playlist* pl = playlist();
    m_jumpFound  = false;
    if(!pl) {
        return;
    }
    for(const Item& item : m_items) {
        if(!item.header) {
            continue;
        }
        bool match{false};
        for(int i{m_groups[item.group].first}; i < m_groups[item.group].first + m_groups[item.group].count && !match; ++i) {
            if(const auto t = pl->track(i)) {
                match = t->effectiveAlbumArtist().startsWith(text, Qt::CaseInsensitive)
                     || t->artist().startsWith(text, Qt::CaseInsensitive) || t->album().startsWith(text, Qt::CaseInsensitive);
            }
        }
        if(match) {
            m_jumpFound = true;
            std::set<int> sel;
            for(int i{m_groups[item.group].first}; i < m_groups[item.group].first + m_groups[item.group].count; ++i) {
                sel.insert(i);
            }
            selectIndexes(sel);
            m_focus = m_anchor = m_groups[item.group].first;
            scrollTo(item.y);
            return;
        }
    }
}

bool PlaylistWidget::event(QEvent* event)
{
    // styled tooltips for truncated text
    if(event->type() == QEvent::ToolTip) {
        auto* help    = static_cast<QHelpEvent*>(event);
        const int idx = itemAt(help->pos());
        Playlist* pl  = playlist();
        if(idx >= 0 && pl) {
            const Item& item = m_items[idx];
            if(const auto t = pl->track(item.header ? m_groups[item.group].first : item.index)) {
                const QString text = item.header ? t->effectiveAlbumArtist() + u"\n"_s + t->album()
                                                 : t->effectiveTitle() + u"  ·  "_s + t->artist();
                const QFontMetricsF fm{m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14))};
                if(item.header || fm.horizontalAdvance(t->effectiveTitle()) > width() - m_theme->scale(200)) {
                    QToolTip::showText(help->globalPos(), text, this);
                    return true;
                }
            }
        }
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    return FyWidget::event(event);
}

void PlaylistWidget::drawScrollbar(QPainter& p)
{
    if(!scrollbarVisible()) {
        return;
    }
    const Palette& pal = m_theme->palette();
    const QColor thumb = m_theme->compactMode() ? Glass::scrollbar()
                          : (m_scrollDrag || m_scrollbarHover) ? pal.p(u"sbar_thumb_hovered"_s)
                                                               : pal.p(u"sbar_thumb_normal"_s);
    p.fillRect(scrollbarThumb(), thumb);
}

// PlaylistHeader.draw_normal_header
void PlaylistWidget::drawHeader(QPainter& p, const Item& item, int y)
{
    Playlist* pl = playlist();
    const auto trackOpt = pl ? pl->track(m_groups[item.group].first) : std::nullopt;
    if(!trackOpt) {
        return;
    }
    const Track& t     = *trackOpt;
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    const QColor accent = m_theme->compactAccent();
    const double w     = width();
    const double h     = item.h;
    const bool playing = groupIsPlaying(item.group);
    const QString state = playing ? u"playing"_s : u"normal"_s;

    // compact layout: light glass text on the shared backdrop; the playing album carries the accent
    const QColor artistColour = compact ? (playing ? accent : Glass::text()) : pal.p(u"header_artist_"_s + state);
    const QColor albumColour  = compact ? Glass::secondaryText() : pal.p(u"header_album_"_s + state);
    const QColor infoColour   = compact ? Glass::mutedText() : pal.p(u"header_info_"_s + state);
    const QColor dateColour   = compact ? Glass::mutedText() : pal.p(u"header_date_"_s + state);
    const QColor lineColour   = compact ? Glass::line() : pal.p(u"header_line_"_s + state);

    const double headerFont = m_theme->hdQhd4k(15, 17, 17);
    const double rowFont    = m_theme->hdQhd4k(12, 14, 14);
    const QFont artistFont  = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, headerFont + 3);
    const QFont albumFont   = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, headerFont);
    const QFont dateFont    = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, headerFont + 3);
    const QFont infoFont    = m_theme->font(u"Segoe UI"_s, {}, rowFont - 1);
    const QFont coverFont   = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, rowFont - 1);

    p.save();
    p.translate(0, y);
    p.setRenderHint(QPainter::Antialiasing, false);

    if(playing) {
        const bool scrollbar = m_contentHeight > listRect().height() && scrollbarVisible();
        p.fillRect(QRectF{0, 0, scrollbar ? w - m_theme->scale(12) : w, h},
                   compact ? Glass::rowAccent(accent) : pal.p(u"header_nowplaying_bg"_s));
        p.fillRect(QRectF{0, 0, m_theme->scale(8), h},
                   compact ? accent : pal.p(u"header_sideMarker"_s));
    }

    const auto text = [&p](const QString& str, const QFont& font, const QColor& colour, const QRectF& box,
                           Qt::Alignment align) {
        if(str.isEmpty() || box.width() <= 0) {
            return;
        }
        const double pad  = gdipPad(font);
        const QRectF inner = box.adjusted(pad, 0, -pad, 0);
        p.setFont(font);
        p.setPen(colour);
        p.drawText(inner, static_cast<int>(align),
                   QFontMetricsF{font}.elidedText(str, Qt::ElideRight, std::max(0.0, inner.width())));
    };

    double leftPad = m_theme->scale(10);

    // * ART BOX * //
    {
        const double pad     = m_theme->scale(6);
        const double spacing = m_theme->scale(2);
        const double artMax  = h - m_theme->scale(16);
        const double boxSize = artMax + spacing * 2;
        const double boxX    = pad * 3;
        double boxY          = pad;
        double boxW          = boxSize;
        double boxH          = boxSize;

        const QPixmap art = groupCover(item.group);
        const bool loaded = m_covers.contains(groupKey(t));
        if(!art.isNull()) {
            const double artW = art.width() / art.devicePixelRatio();
            const double artH = art.height() / art.devicePixelRatio();
            const double artX = boxX + spacing;
            double artY       = boxY + spacing;
            if(artH > artW) {
                boxW = artW + spacing * 2;
            }
            else {
                boxH = artH + spacing * 2;
                artY += std::round((artMax - artH) / 2);
                boxY = artY - spacing;
            }
            p.drawPixmap(QPointF{artX, artY}, art);
        }
        else {
            p.setFont(coverFont);
            p.setPen(playing ? artistColour : (compact ? Glass::mutedText() : pal.p(u"row_title_normal"_s)));
            p.drawText(QRectF{boxX, boxY, boxSize, boxSize}, Qt::AlignCenter, loaded ? u"NO COVER"_s : u"LOADING"_s);
        }
        p.setPen(QPen{lineColour, 1});
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRectF{boxX + 0.5, boxY + 0.5, boxW - 1, boxH - 1});
        leftPad += boxX + boxW;
    }

    const double partH = h / 3;
    double part2X      = leftPad;
    double part2RightPad{0};

    // * DATE * //
    const QString date = groupYear(t);
    if(!date.isEmpty()) {
        const double dateW = std::ceil(gdipWidth(dateFont, date) + 5);
        const double dateX = w - dateW;
        text(date, dateFont, dateColour, QRectF{dateX, 0, dateW, h - 4}, Qt::AlignVCenter | Qt::AlignLeft);
        part2RightPad += w - dateX;
    }

    // * ARTIST * //
    const QString artist = groupArtist(t);
    text(artist, artistFont, artistColour, QRectF{leftPad, 0, w - leftPad * 2, partH}, Qt::AlignBottom | Qt::AlignLeft);

    // * ALBUM * //
    const QString album = t.album();
    if(!album.isEmpty()) {
        text(album, albumFont, albumColour, QRectF{leftPad, partH, w - leftPad - (part2RightPad + 5), partH},
             Qt::AlignVCenter | Qt::AlignLeft);
        part2X += std::ceil(gdipWidth(albumFont, album));
    }

    // * INFO * //
    {
        const double infoX = leftPad;
        const double infoY = 2 * partH - (m_theme->resolution() == GeorgiaTheme::Res::UHD ? 5 : 0);
        const double infoW = w - infoX;
        const QFontMetricsF infoFm{infoFont};

        const QString genre = t.genres().join(u" • "_s);
        double genreW{0};
        if(!genre.isEmpty()) {
            genreW = std::ceil(gdipWidth(infoFont, genre));
            text(genre, infoFont, infoColour, QRectF{infoX, infoY, infoW, partH}, Qt::AlignTop | Qt::AlignLeft);
        }

        const int count = m_groups[item.group].count;
        QString info    = groupCodec(t) + u" | %1 %2"_s.arg(count).arg(count == 1 ? u"Track"_s : u"Tracks"_s);
        if(!genre.isEmpty()) {
            info = u" | "_s + info;
        }
        if(m_groups[item.group].duration > 0) {
            info += u" | Time: "_s + formatDuration(m_groups[item.group].duration);
        }
        // show_rating_header: average of the rated tracks
        double ratingSum{0};
        int rated{0};
        for(int i{m_groups[item.group].first}; i < m_groups[item.group].first + m_groups[item.group].count; ++i) {
            if(const auto rt = pl->track(i); rt && rt->rating() > 0) {
                ratingSum += rt->rating() * 5;
                ++rated;
            }
        }
        if(rated > 0) {
            info += u" | Rating: "_s + QString::number(std::round(ratingSum / rated * 10) / 10);
        }
        const double infoTextW = std::ceil(gdipWidth(infoFont, info));
        text(info, infoFont, infoColour, QRectF{infoX + genreW, infoY + 1, infoW - genreW - m_theme->scale(20), partH},
             Qt::AlignTop | Qt::AlignLeft);

        const QString label = groupLabel(t);
        if(!label.isEmpty()) {
            const double labelW = std::ceil(gdipWidth(infoFont, label) + 10);
            // Only when it fits after genre + info (Georgia's label hyperlinks skip overlapping labels)
            if(w - labelW - 10 > infoX + genreW + infoTextW) {
                text(label, infoFont, infoColour, QRectF{w - labelW - 10, infoY, labelW, partH},
                     Qt::AlignTop | Qt::AlignRight);
            }
        }

        // Info line
        const double infoTextH = std::ceil(infoFm.lineSpacing() + 5);
        const double lineX2    = w - m_theme->scale(20);
        const double lineY     = std::floor(infoY + infoTextH) + 0.5;
        if(lineX2 - leftPad > 0) {
            p.setPen(QPen{lineColour, 1});
            p.drawLine(QPointF{leftPad, lineY}, QPointF{lineX2, lineY});
        }
    }

    // * PART 2 ALBUM LINE * //
    {
        double lineX1 = part2X;
        if(lineX1 != leftPad) {
            lineX1 += m_theme->resolution() == GeorgiaTheme::Res::UHD ? 20 : 9;
        }
        const double albumHeight = QFontMetricsF{albumFont}.lineSpacing();
        const double dateHeight  = QFontMetricsF{dateFont}.lineSpacing();
        const double lineX2
            = w - part2RightPad - (!date.isEmpty() ? (m_theme->resolution() == GeorgiaTheme::Res::UHD ? 58 : 25) : m_theme->scale(20));
        const double albumBottom = h / 3 + albumHeight - m_theme->scale(6);
        const double dateBottom  = h / 3 + dateHeight - m_theme->scale(6);
        const double lineY       = std::floor(album.isEmpty() ? std::round(h / 2) : std::max(albumBottom, dateBottom)) + 0.5;
        if(lineX2 - lineX1 > 0) {
            p.setPen(QPen{lineColour, 1});
            p.drawLine(QPointF{lineX1, lineY}, QPointF{lineX2, lineY});
        }
    }

    p.restore();
}

// PlaylistDiscHeader.draw
void PlaylistWidget::drawDiscHeader(QPainter& p, const Item& item, int y)
{
    Playlist* pl = playlist();
    if(!pl) {
        return;
    }
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    const QColor accent = m_theme->compactAccent();
    const double w     = width();
    const double h     = item.h;
    const bool uhd     = m_theme->resolution() == GeorgiaTheme::Res::UHD;

    bool selected{item.discCount > 0};
    uint64_t duration{0};
    for(int i{item.index}; i < item.index + item.discCount; ++i) {
        selected = selected && m_selected.contains(i);
        if(const auto t = pl->track(i)) {
            duration += t->duration();
        }
    }

    const QFont font   = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14));
    const QColor colour = compact ? (selected ? accent : Glass::secondaryText())
                                  : (selected ? pal.p(u"row_title_selected"_s) : pal.p(u"row_title_normal"_s));

    p.save();
    p.translate(0, y);
    p.setRenderHint(QPainter::Antialiasing, false);
    if(selected) {
        p.fillRect(QRectF{0, 0, m_theme->scale(8), h - 1},
                   compact ? accent : pal.p(u"row_sideMarker"_s));
    }

    const double curX     = m_theme->scale(20);
    const double rightPad = m_theme->scale(20);
    const double pad      = gdipPad(font);
    p.setFont(font);
    p.setPen(colour);
    p.drawText(QRectF{curX + pad, 0, w - curX - 2 * pad, h}, Qt::AlignVCenter | Qt::AlignLeft, item.discTitle);
    const double discW = std::ceil(gdipWidth(font, item.discTitle) + 14);

    const QString tracks = u"%1 Track%2 - %3"_s.arg(item.discCount)
                               .arg(item.discCount > 1 ? u"s"_s : QString{})
                               .arg(formatDuration(duration));
    const double tracksW = std::ceil(gdipWidth(font, tracks) + 20);
    const double tracksX = w - tracksW - rightPad;
    p.drawText(QRectF{tracksX, 0, tracksW - pad, h}, Qt::AlignVCenter | Qt::AlignRight, tracks);

    const double lineY  = std::round(h / 2) + m_theme->scale(4) + 0.5;
    const double lineX1 = uhd ? curX + discW + 5 : curX + discW - 5;
    const double lineX2 = uhd ? w - tracksW - 40 : w - tracksW - 10;
    if(lineX2 > lineX1) {
        p.setPen(QPen{compact ? Glass::line() : pal.p(u"row_disc_subheader_line"_s), 1});
        p.drawLine(QPointF{lineX1, lineY}, QPointF{lineX2, lineY});
    }
    p.restore();
}

// PlaylistRow.draw
void PlaylistWidget::drawRow(QPainter& p, const Item& item, int y)
{
    Playlist* pl        = playlist();
    const auto trackOpt = pl ? pl->track(item.index) : std::nullopt;
    if(!trackOpt) {
        return;
    }
    const Track& t       = *trackOpt;
    const Palette& pal   = m_theme->palette();
    const bool compact   = m_theme->compactMode();
    const QColor accent  = m_theme->compactAccent();
    const double x       = 0;
    const double w       = width();
    const double h       = item.h;
    const bool selected  = m_selected.contains(item.index);
    const bool playing   = isPlayingIndex(item.index);
    const bool scrollbar = scrollbarVisible();
    const int itemIdx    = static_cast<int>(&item - m_items.data());
    const bool hovered   = itemIdx == m_hoverItem;

    const double rowFont    = m_theme->hdQhd4k(12, 14, 14);
    const QFont titleNormal = m_theme->font(u"Segoe UI"_s, {}, rowFont);
    QFont titleFont         = titleNormal;
    const QFont iconFont    = m_theme->symbols(rowFont + 1);
    const QFont countFont   = m_theme->font(u"Segoe UI"_s, {}, rowFont - 3);
    const QFont ratingFont  = m_theme->symbols(rowFont + 2);

    p.save();
    p.translate(0, y);
    p.setRenderHint(QPainter::Antialiasing, false);

    QColor titleColour = compact ? Glass::secondaryText()
                        : hovered ? pal.p(u"row_title_hovered"_s)
                                  : pal.p(u"row_title_normal"_s);

    if(selected) {
        titleColour = compact ? Glass::text() : pal.p(u"row_title_selected"_s);
        if(!playing) {
            p.setPen(QPen{compact ? Glass::line() : pal.p(u"row_selection_frame"_s), 1});
            p.setBrush(Qt::NoBrush);
            const double frameW = scrollbar ? w - m_theme->scale(13) : w;
            p.drawRect(QRectF{x + 0.5, 0.5, frameW - 1, h - 1});
            p.fillRect(QRectF{x, 0, m_theme->scale(8), h},
                       compact ? accent : pal.p(u"row_sideMarker"_s));
        }
    }

    if(playing) {
        titleColour = compact ? accent : pal.p(u"row_title_playing"_s);
        p.fillRect(QRectF{x, 0, scrollbar ? w - m_theme->scale(12) : w, h},
                   compact ? Glass::rowAccent(accent) : pal.p(u"row_nowplaying_bg"_s));
        p.fillRect(QRectF{x, 0, m_theme->scale(8), h},
                   compact ? accent : pal.p(u"row_sideMarker"_s));
    }
    else if(compact && hovered && !selected) {
        p.fillRect(QRectF{x, 0, scrollbar ? w - m_theme->scale(12) : w, h}, Glass::hover());
    }

    const auto drawText = [&p](const QString& str, const QFont& font, const QColor& colour, const QRectF& box,
                               Qt::Alignment align) {
        if(str.isEmpty() || box.width() <= 0) {
            return;
        }
        const double pad   = gdipPad(font);
        const QRectF inner = box.adjusted(pad, 0, -pad, 0);
        p.setFont(font);
        p.setPen(colour);
        p.drawText(inner, static_cast<int>(align),
                   QFontMetricsF{font}.elidedText(str, Qt::ElideRight, std::max(0.0, inner.width())));
    };

    double curX     = x + m_theme->scale(20);
    double rightPad = m_theme->scale(20);

    // * LENGTH * //
    {
        const double lengthW  = m_theme->scale(60);
        const QString length  = t.duration() > 0 ? formatLength(t.duration()) : QString{};
        if(!length.isEmpty()) {
            const double lengthX = x + w - lengthW - rightPad;
            drawText(length, titleFont, titleColour, QRectF{lengthX, 0, lengthW, h}, Qt::AlignVCenter | Qt::AlignRight);
        }
        rightPad += std::max(lengthW, std::ceil(gdipWidth(titleFont, length) + 10));
    }

    // * RATING (stars only when set; showPlaylistRatingGrid is off) * //
    {
        const double btnW    = m_theme->scale(rowFont + 2);
        const double ratingW = btnW * 5;
        const int stars      = static_cast<int>(std::round(t.rating() * 5));
        double starX         = x + w - ratingW - rightPad;
        for(int j{0}; j < 5 && j < stars; ++j) {
            p.setFont(ratingFont);
            p.setPen(QColor{0, 0, 0, 100});
            p.drawText(QRectF{starX, 0, btnW + 1, h + 2}, Qt::AlignCenter, SymStarFull);
            p.setPen(compact ? accent : pal.p(u"row_rating_color"_s));
            p.drawText(QRectF{starX, 0, btnW, h}, Qt::AlignCenter, SymStarFull);
            starX += btnW;
        }
        rightPad += ratingW + 10;
    }

    // * COUNT * //
    if(t.playCount() > 0) {
        const QString count = u"%1 |"_s.arg(t.playCount());
        const double countW = std::ceil(gdipWidth(countFont, count));
        const double countX = x + w - countW - rightPad;
        p.setFont(countFont);
        p.setPen(titleColour);
        p.drawText(QRectF{countX, 0, countW, h}, Qt::AlignCenter, count);
        rightPad += countW;
    }

    // * TITLE * //
    {
        // foobar2000's %tracknumber% is zero-padded to two digits
        QString number = t.trackNumber();
        if(bool ok{false}; number.toInt(&ok) >= 0 && ok && number.size() < 2) {
            number = number.rightJustified(2, u'0');
        }
        if(number.isEmpty()) {
            number = u"%1"_s.arg(item.indexInGroup + 1, 2, 10, QChar{u'0'});
        }
        const QString trackNumbers = playing ? u"      "_s : number + u". "_s;
        const QString titleText    = trackNumbers + u" "_s + t.effectiveTitle();
        const double titleW        = w - rightPad - m_theme->scale(44);
        drawText(titleText, titleFont, titleColour, QRectF{curX, 0, titleW, h}, Qt::AlignVCenter | Qt::AlignLeft);
        if(playing) {
            const bool paused = m_theme->player()->playState() == Player::PlayState::Paused;
            drawText(paused ? SymPause : SymPlay, iconFont, titleColour, QRectF{curX, 0, titleW, h},
                     Qt::AlignVCenter | Qt::AlignLeft);
        }
    }

    p.restore();
}

void PlaylistWidget::updateDrop(const QPoint& pos)
{
    const QRect list = listRect();
    // autoscroll near the edges
    const int edge  = rowHeight();
    m_dropBoundary  = pos.y() < list.top() + edge || pos.y() > list.bottom() - edge;
    if(m_dropBoundary && !m_autoScrollTimer.isActive()) {
        m_autoScrollTimer.start(50, this);
    }
    else if(!m_dropBoundary) {
        m_autoScrollTimer.stop();
    }

    Playlist* pl = playlist();
    if(!pl) {
        return;
    }
    const QPoint clamped{pos.x(), std::clamp(pos.y(), list.top(), list.bottom())};
    const int idx = itemAt(clamped);
    if(idx < 0) {
        // below the last item: append
        m_dropIndex = pl->trackCount();
        m_dropLineY = m_contentHeight - 1;
    }
    else {
        const Item& item  = m_items[idx];
        const int localY  = clamped.y() - list.top() + m_scroll - item.y;
        if(item.header || item.disc) {
            m_dropIndex = item.header ? m_groups[item.group].first : item.index;
            m_dropLineY = item.y + 1; // top of the header: before the album/disc
        }
        else if(localY < item.h / 2) {
            m_dropIndex = item.index;
            m_dropLineY = item.y + 1;
        }
        else {
            m_dropIndex = item.index + 1;
            m_dropLineY = item.y + item.h - 1;
        }
    }
    update();
}

// Files from a file manager or tracks from fooyin views (library tree etc.)
void PlaylistWidget::dragEnterEvent(QDragEnterEvent* event)
{
    const QMimeData* mime = event->mimeData();
    if(playlist() && !playlist()->isLocked()
       && (mime->hasUrls() || mime->hasFormat(QString::fromLatin1(Constants::Mime::Tracks))
           || TrackMimeData::tracksFrom(mime))) {
        m_externalDrag = true;
        event->acceptProposedAction();
        updateDrop(event->position().toPoint());
        return;
    }
    event->ignore();
}

void PlaylistWidget::dragMoveEvent(QDragMoveEvent* event)
{
    if(m_externalDrag) {
        updateDrop(event->position().toPoint());
        event->acceptProposedAction();
    }
}

void PlaylistWidget::dragLeaveEvent(QDragLeaveEvent* event)
{
    m_externalDrag = false;
    m_autoScrollTimer.stop();
    m_dropLineY = -1;
    update();
    FyWidget::dragLeaveEvent(event);
}

void PlaylistWidget::dropEvent(QDropEvent* event)
{
    m_externalDrag = false;
    m_autoScrollTimer.stop();
    m_dropLineY = -1;
    update();
    Playlist* pl = playlist();
    if(!pl || pl->isLocked()) {
        return;
    }
    if(const auto tracks = TrackMimeData::tracksFrom(event->mimeData()); tracks && !tracks->empty()) {
        m_playlistHandler->appendToPlaylist(pl->id(), *tracks);
    }
    else if(event->mimeData()->hasUrls() && m_interactor) {
        m_interactor->filesToPlaylist(event->mimeData()->urls(), pl->id());
    }
    event->acceptProposedAction();
}

void PlaylistWidget::finishDrop()
{
    m_dragging = false;
    m_autoScrollTimer.stop();
    unsetCursor();
    Playlist* pl = playlist();
    const int dropIndex = m_dropIndex;
    m_dropIndex         = -1;
    m_dropLineY         = -1;
    update();
    if(!pl || pl->isLocked() || dropIndex < 0 || m_selected.empty()) {
        return;
    }

    PlaylistTrackList moved;
    PlaylistTrackList rest;
    int insertAt{0};
    for(int i{0}; i < pl->trackCount(); ++i) {
        const auto pt = pl->playlistTrack(i);
        if(!pt) {
            continue;
        }
        if(m_selected.contains(i)) {
            moved.push_back(*pt);
        }
        else {
            if(i < dropIndex) {
                ++insertAt;
            }
            rest.push_back(*pt);
        }
    }
    // no-op drop (onto itself)
    PlaylistTrackList result = rest;
    result.insert(result.begin() + insertAt, moved.begin(), moved.end());
    bool changed{false};
    for(int i{0}; i < static_cast<int>(result.size()); ++i) {
        if(result[i].entryId != pl->playlistTrack(i)->entryId) {
            changed = true;
            break;
        }
    }
    if(!changed) {
        return;
    }

    m_playlistHandler->replacePlaylistTracks(pl->id(), result);
    std::set<int> newSel;
    for(int i{0}; i < static_cast<int>(moved.size()); ++i) {
        newSel.insert(insertAt + i);
    }
    selectIndexes(newSel);
    m_anchor = insertAt;
    m_focus  = insertAt;
}

void PlaylistWidget::timerEvent(QTimerEvent* event)
{
    if(event->timerId() == m_jumpTimer.timerId()) {
        m_jumpTimer.stop();
        m_jumpText.clear();
        update();
        return;
    }
    if(event->timerId() == m_autoScrollTimer.timerId()) {
        const QPoint pos = mapFromGlobal(QCursor::pos());
        if(!m_dragging && !m_externalDrag) {
            m_autoScrollTimer.stop();
            return;
        }
        setScroll(m_scroll + (pos.y() < listRect().top() + rowHeight() ? -rowHeight() : rowHeight()));
        updateDrop(pos);
        return;
    }
    if(event->timerId() != m_plmanTimer.timerId()) {
        FyWidget::timerEvent(event);
        return;
    }
    m_plmanAlpha = m_plmanHover ? std::min(255, m_plmanAlpha + HoverInStep) : std::max(0, m_plmanAlpha - HoverOutStep);
    if(m_plmanAlpha == 0 || m_plmanAlpha == 255) {
        m_plmanTimer.stop();
    }
    update(0, 0, width(), plmanHeight());
}

void PlaylistWidget::wheelEvent(QWheelEvent* event)
{
    const int steps = event->angleDelta().y() / 40; // 3 rows per notch
    const int from  = m_scrollAnim->state() == QAbstractAnimation::Running ? m_scrollTarget : m_scroll;
    scrollTo(from - steps * rowHeight());
    event->accept();
}

void PlaylistWidget::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    if(m_scrollDrag) {
        const QRect list    = listRect();
        const QRectF thumb  = scrollbarThumb();
        const double range  = list.height() - thumb.height();
        const double offset = pos.y() - m_scrollDragOffset - list.top();
        m_scrollAnim->stop();
        setScroll(range > 0 ? static_cast<int>(std::round(offset / range * maxScroll())) : 0);
        return;
    }

    if(event->buttons() & Qt::LeftButton && (m_dragCandidate || m_dragging)) {
        if(!m_dragging && (pos - m_pressPos).manhattanLength() >= QApplication::startDragDistance()
           && !m_selected.empty()) {
            m_dragging = true;
            m_pendingSelect.clear();
            setCursor(Qt::ClosedHandCursor);
        }
        if(m_dragging) {
            updateDrop(pos);
            return;
        }
    }

    const bool plmanHover = pos.y() < plmanHeight();
    if(plmanHover != m_plmanHover) {
        m_plmanHover = plmanHover;
        if(!m_plmanTimer.isActive()) {
            m_plmanTimer.start(25, this);
        }
    }

    const bool sbHover = pos.x() >= width() - m_theme->scale(12) && listRect().contains(pos);
    const int hover    = itemAt(pos);
    if(sbHover != m_scrollbarHover || hover != m_hoverItem) {
        m_scrollbarHover = sbHover;
        m_hoverItem      = hover;
        update();
    }
    FyWidget::mouseMoveEvent(event);
}

void PlaylistWidget::leaveEvent(QEvent* event)
{
    m_hoverItem      = -1;
    m_scrollbarHover = false;
    if(m_plmanHover) {
        m_plmanHover = false;
        if(!m_plmanTimer.isActive()) {
            m_plmanTimer.start(25, this);
        }
    }
    update();
    FyWidget::leaveEvent(event);
}

void PlaylistWidget::mousePressEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    setFocus(Qt::MouseFocusReason);

    if(event->button() == Qt::LeftButton && scrollbarVisible() && pos.x() >= width() - m_theme->scale(12)
       && listRect().contains(pos)) {
        const QRectF thumb = scrollbarThumb();
        if(thumb.contains(pos)) {
            m_scrollDrag       = true;
            m_scrollDragOffset = static_cast<int>(pos.y() - thumb.top());
        }
        else {
            const int page = listRect().height() - rowHeight();
            scrollTo(m_scroll + (pos.y() < thumb.top() ? -page : page));
        }
        return;
    }

    if(pos.y() < plmanHeight() && event->button() == Qt::LeftButton && m_history.size() > 1) {
        for(const bool forward : {false, true}) {
            if(historyButton(forward).contains(pos)) {
                const int target = m_historyPos + (forward ? 1 : -1);
                if(target >= 0 && target < static_cast<int>(m_history.size())) {
                    m_historyPos = target;
                    setPlaylist(m_playlistHandler->playlistByDbId(m_history[target]), false);
                }
                return;
            }
        }
    }
    if(pos.y() < plmanHeight() && (event->button() == Qt::LeftButton || event->button() == Qt::RightButton)) {
        showPlaylistMenu(mapToGlobal(QPoint{width() / 2 - m_theme->scaleI(60), plmanHeight()}));
        return;
    }

    const int idx = itemAt(pos);
    if(idx < 0) {
        if(event->button() == Qt::LeftButton && pos.y() >= plmanHeight()) {
            selectIndexes({});
        }
        FyWidget::mousePressEvent(event);
        return;
    }

    const Item& item = m_items[idx];
    std::set<int> target;
    if(item.header) {
        const Group& g = m_groups[item.group];
        for(int i{g.first}; i < g.first + g.count; ++i) {
            target.insert(i);
        }
    }
    else if(item.disc) {
        for(int i{item.index}; i < item.index + item.discCount; ++i) {
            target.insert(i);
        }
    }
    else {
        target.insert(item.index);
    }

    if(event->button() == Qt::RightButton) {
        if(!std::ranges::includes(m_selected, target)) {
            m_anchor = *target.begin();
            m_focus  = *target.begin();
            selectIndexes(target);
        }
        return;
    }
    if(event->button() != Qt::LeftButton) {
        return;
    }

    const auto mods = event->modifiers();
    m_pressPos      = pos;
    m_dragCandidate = !(mods & (Qt::ShiftModifier | Qt::ControlModifier)) && playlist() && !playlist()->isLocked();
    m_pendingSelect.clear();
    if(m_dragCandidate && std::ranges::includes(m_selected, target)) {
        // keep a multi-selection intact so it can be dragged; collapse on release if no drag happens
        m_pendingSelect = target;
        m_anchor        = *target.begin();
        m_focus         = *target.begin();
        return;
    }
    if(mods & Qt::ShiftModifier && m_anchor >= 0) {
        std::set<int> range;
        const int from = std::min(m_anchor, *target.begin());
        const int to   = std::max(m_anchor, *target.rbegin());
        for(int i{from}; i <= to; ++i) {
            range.insert(i);
        }
        if(mods & Qt::ControlModifier) {
            range.insert(m_selected.begin(), m_selected.end());
        }
        m_focus = *target.begin();
        selectIndexes(range);
    }
    else if(mods & Qt::ControlModifier) {
        std::set<int> sel = m_selected;
        const bool allSelected = std::ranges::includes(sel, target);
        for(const int i : target) {
            if(allSelected) {
                sel.erase(i);
            }
            else {
                sel.insert(i);
            }
        }
        m_anchor = *target.begin();
        m_focus  = *target.begin();
        selectIndexes(sel);
    }
    else {
        m_anchor = *target.begin();
        m_focus  = *target.begin();
        selectIndexes(target);
    }
}

void PlaylistWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if(m_scrollDrag) {
        m_scrollDrag = false;
        update();
        return;
    }
    if(event->button() == Qt::LeftButton) {
        m_dragCandidate = false;
        if(m_dragging) {
            finishDrop();
            return;
        }
        if(!m_pendingSelect.empty()) {
            selectIndexes(m_pendingSelect);
            m_pendingSelect.clear();
        }
    }
    FyWidget::mouseReleaseEvent(event);
}

void PlaylistWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if(event->button() != Qt::LeftButton) {
        return;
    }
    const int idx = itemAt(event->position().toPoint());
    if(idx < 0) {
        return;
    }
    const Item& item = m_items[idx];
    playIndex(item.header ? m_groups[item.group].first : item.index); // disc headers: first track of the disc
}

void PlaylistWidget::keyPressEvent(QKeyEvent* event)
{
    Playlist* pl = playlist();
    if(!pl || pl->trackCount() == 0) {
        FyWidget::keyPressEvent(event);
        return;
    }
    const int count = pl->trackCount();
    const int page  = std::max(1, listRect().height() / rowHeight() - 1);
    int next        = m_focus < 0 ? 0 : m_focus;

    switch(event->key()) {
        case Qt::Key_Up:
            next = std::max(0, next - 1);
            break;
        case Qt::Key_Down:
            next = std::min(count - 1, next + 1);
            break;
        case Qt::Key_PageUp:
            next = std::max(0, next - page);
            break;
        case Qt::Key_PageDown:
            next = std::min(count - 1, next + page);
            break;
        case Qt::Key_Home:
            next = 0;
            break;
        case Qt::Key_End:
            next = count - 1;
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if(m_focus >= 0) {
                playIndex(m_focus);
            }
            return;
        case Qt::Key_Delete:
            if(!m_selected.empty() && !pl->isLocked()) {
                m_playlistHandler->removePlaylistTracks(pl->id(), {m_selected.begin(), m_selected.end()});
                m_selected.clear();
            }
            return;
        case Qt::Key_A:
            if(event->modifiers() & Qt::ControlModifier) {
                std::set<int> all;
                for(int i{0}; i < count; ++i) {
                    all.insert(i);
                }
                selectIndexes(all);
                return;
            }
            [[fallthrough]];
        default: {
            // JumpSearch: type to jump to an artist/album
            const QString typed = event->text();
            if(!typed.isEmpty() && typed.at(0).isPrint() && !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
                m_jumpText += typed;
                jumpSearch(m_jumpText);
                m_jumpTimer.start(1200, this);
                update();
                return;
            }
            FyWidget::keyPressEvent(event);
            return;
        }
    }

    if(event->modifiers() & Qt::ShiftModifier) {
        if(m_anchor < 0) {
            m_anchor = next;
        }
        std::set<int> range;
        for(int i{std::min(m_anchor, next)}; i <= std::max(m_anchor, next); ++i) {
            range.insert(i);
        }
        m_focus = next;
        selectIndexes(range);
    }
    else {
        m_anchor = next;
        m_focus  = next;
        selectIndexes({next});
    }
    ensureVisible(next);
}

void PlaylistWidget::contextMenuEvent(QContextMenuEvent* event)
{
    if(event->pos().y() < plmanHeight()) {
        return; // handled by the playlist manager button
    }
    if(m_selected.empty()) {
        showPlaylistMenu(event->globalPos());
        return;
    }
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    addSortMenu(menu);
    menu->addSeparator();
    m_selectionController->addTrackPlaylistContextMenu(menu);
    m_selectionController->addTrackQueueContextMenu(menu);
    menu->addSeparator();
    m_selectionController->addTrackContextMenu(menu, m_context);
    menu->popup(event->globalPos());
}

void PlaylistWidget::selectIndexes(const std::set<int>& indexes)
{
    m_selected = indexes;
    updateSelectionController();
    update();
}

void PlaylistWidget::updateSelectionController()
{
    Playlist* pl = playlist();
    if(!pl) {
        return;
    }
    TrackSelection selection;
    for(const int i : m_selected) {
        if(const auto pt = pl->playlistTrack(i)) {
            selection.tracks.push_back(pt->track);
            selection.playlistIndexes.push_back(i);
            selection.playlistEntryIds.push_back(pt->entryId);
        }
    }
    selection.playlistId     = pl->id();
    selection.playlistBacked = !selection.playlistIndexes.empty();
    if(!selection.playlistIndexes.empty()) {
        selection.primaryPlaylistIndex = selection.playlistIndexes.front();
    }
    m_selectionController->changeSelectedTracks(m_context, selection);
}

void PlaylistWidget::playIndex(int index)
{
    Playlist* pl = playlist();
    if(!pl || index < 0 || index >= pl->trackCount()) {
        return;
    }
    pl->changeCurrentIndex(index);
    m_theme->player()->startPlayback(pl);
}

void PlaylistWidget::ensureVisible(int index)
{
    const auto it = std::ranges::find_if(m_items, [index](const Item& item) {
        return !item.header && !item.disc && item.index == index;
    });
    if(it == m_items.end()) {
        return;
    }
    const int listH = listRect().height();
    if(it->y < m_scroll) {
        // keep the album/disc header in view when moving to its first track
        auto top = it;
        while(top != m_items.begin() && (std::prev(top)->header || std::prev(top)->disc)) {
            --top;
        }
        scrollTo(top->y);
    }
    else if(it->y + it->h > m_scroll + listH) {
        scrollTo(it->y + it->h - listH);
    }
}

void PlaylistWidget::scrollToPlaying()
{
    Playlist* pl = playlist();
    if(!pl || !m_theme->isPlaying()) {
        return;
    }
    const PlaylistTrack current = m_theme->player()->currentPlaylistTrack();
    if(current.playlistId == pl->id()) {
        ensureVisible(current.indexInPlaylist);
    }
}
} // namespace Fooyin::Georgia
