#include "explorerwidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"
#include "glassstyle.h"

#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <gui/coverprovider.h>
#include <gui/trackselectioncontroller.h>
#include <utils/actions/widgetcontext.h>

#include <QCollator>
#include <QColor>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QPainter>
#include <QVariantAnimation>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {
// gr-helpers.js TintColor / ShadeColor
QColor tint(const QColor& c, double percent)
{
    const auto v = [percent](int x) { return std::min(255, static_cast<int>(std::round(x + (255 - x) * percent / 100))); };
    return QColor{v(c.red()), v(c.green()), v(c.blue()), c.alpha()};
}

QColor shade(const QColor& c, double percent)
{
    const auto v = [percent](int x) {
        const double shift = std::max(x * percent / 100, percent / 2);
        return std::max(0, static_cast<int>(std::round(x - shift)));
    };
    return QColor{v(c.red()), v(c.green()), v(c.blue()), c.alpha()};
}

// relative luminance (Color.LUM)
double luminance(const QColor& c)
{
    const auto lin = [](double v) {
        v /= 255;
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.red()) + 0.7152 * lin(c.green()) + 0.0722 * lin(c.blue());
}

QString formatDuration(uint64_t ms)
{
    const uint64_t secs = ms / 1000;
    const uint64_t h    = secs / 3600;
    const uint64_t m    = (secs % 3600) / 60;
    const uint64_t s    = secs % 60;
    if(h > 0) {
        return u"%1:%2:%3"_s.arg(h).arg(m, 2, 10, QChar{u'0'}).arg(s, 2, 10, QChar{u'0'});
    }
    return u"%1:%2"_s.arg(m).arg(s, 2, 10, QChar{u'0'});
}

QString albumArtistOf(const Fooyin::Track& t)
{
    return t.albumArtists().isEmpty() ? t.artist() : t.albumArtists().join(u", "_s);
}

const QChar SymClose{0xF2D2};
const QChar SymPlay{0x25B6};
const QChar SymPause{0x23F8};
const QChar SymStar{0x25CF}; // RebornSymbols.StarFull
} // namespace

namespace Fooyin::Georgia {
ExplorerWidget::ExplorerWidget(GeorgiaTheme* theme, MusicLibrary* library, TrackSelectionController* selection,
                               CoverRepository* covers, QWidget* parent)
    : QWidget{parent}
    , m_theme{theme}
    , m_library{library}
    , m_selection{selection}
    , m_context{new WidgetContext(this, Context{Id{"Georgia.Explorer"}}, this)}
    , m_coverProvider{new CoverProvider(covers, this)}
    , m_scrollAnim{new QVariantAnimation(this)}
{
    m_coverProvider->setUsePlaceholder(false);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    hide();

    m_scrollAnim->setDuration(250);
    m_scrollAnim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_scrollAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_scroll = v.toDouble();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, [this]() {
        updateColours();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme->player(), &PlayerController::playStateChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, [this]() {
        updateColours();
        update();
    });
    // the backdrop crossfades on a track change: repaint with it, like the other panels do
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));
}

// lib.ex.data.getHandlesArtist: %album artist% or %artist%
TrackList ExplorerWidget::tracksOfArtist(const QString& artist) const
{
    TrackList result;
    for(const Track& t : m_library->tracks()) {
        if(t.albumArtists().contains(artist, Qt::CaseInsensitive) || t.artists().contains(artist, Qt::CaseInsensitive)
           || t.effectiveAlbumArtist().compare(artist, Qt::CaseInsensitive) == 0) {
            result.push_back(t);
        }
    }
    return result;
}

TrackList ExplorerWidget::tracksOfAlbum(const Track& track) const
{
    // same grouping as the library grid: album artist + album, or folder + album when untagged
    const bool tagged = !track.albumArtists().isEmpty();
    TrackList result;
    for(const Track& t : m_library->tracks()) {
        if(t.album() != track.album()) {
            continue;
        }
        if(tagged ? t.albumArtists() == track.albumArtists() : t.directory() == track.directory()) {
            result.push_back(t);
        }
    }
    if(result.empty() && track.isValid()) {
        result.push_back(track);
    }
    return result;
}

void ExplorerWidget::showArtist(const QString& artist)
{
    loadArtist(artist);
    show();
    raise();
    setFocus(Qt::OtherFocusReason);
}

void ExplorerWidget::showAlbum(const Track& track)
{
    loadAlbum(tracksOfAlbum(track));
    show();
    raise();
    setFocus(Qt::OtherFocusReason);
}

void ExplorerWidget::showNowPlaying(bool album)
{
    const Track t = m_theme->track();
    if(!t.isValid()) {
        return;
    }
    if(album) {
        showAlbum(t);
    }
    else {
        showArtist(albumArtistOf(t));
    }
}

void ExplorerWidget::loadArtist(const QString& artist)
{
    m_view   = View::Artist;
    m_artist = artist;
    m_album.clear();
    m_year.clear();
    m_subheader.clear();
    m_albumRating = 0;
    m_albums.clear();
    m_thumbs.clear();
    m_thumbRequests.clear();
    m_selected = -1;
    ++m_requestGeneration;

    QHash<QString, int> index;
    TrackList all = tracksOfArtist(artist);
    for(const Track& t : all) {
        const QString key = t.albumArtists().isEmpty() ? QString{u"d|"_s + t.directory() + t.album()} : QString{u"a|"_s + t.album()};
        auto it           = index.find(key);
        if(it == index.end()) {
            it = index.insert(key, static_cast<int>(m_albums.size()));
            m_albums.push_back({t.album().isEmpty() ? u"?"_s : t.album(), t.year() > 0 ? QString::number(t.year()) : QString{}, {}});
        }
        m_albums[*it].tracks.push_back(t);
    }
    // sortTypeArtist default: by year, then title
    QCollator collator;
    collator.setNumericMode(true);
    std::ranges::stable_sort(m_albums, [&collator](const AlbumEntry& a, const AlbumEntry& b) {
        if(a.year != b.year) {
            return a.year < b.year;
        }
        return collator.compare(a.title, b.title) < 0;
    });

    m_country = all.empty() ? QString{} : all.front().metaValue(u"ARTISTCOUNTRY"_s).split(u';').value(0).trimmed();
    m_tracks.clear();
    m_scroll = m_scrollTarget = 0;
    requestArtwork();
    layoutMetrics();
    update();
}

void ExplorerWidget::loadAlbum(const TrackList& tracks)
{
    if(tracks.empty()) {
        return;
    }
    m_view   = View::Album;
    m_tracks = tracks;
    std::ranges::stable_sort(m_tracks, [](const Track& a, const Track& b) {
        const int da = a.discNumber().toInt();
        const int db = b.discNumber().toInt();
        if(da != db) {
            return da < db;
        }
        const int ta = a.trackNumber().toInt();
        const int tb = b.trackNumber().toInt();
        if(ta != tb) {
            return ta < tb;
        }
        return a.filepath() < b.filepath();
    });
    const Track& first = m_tracks.front();
    m_artist           = albumArtistOf(first);
    m_album            = first.album().isEmpty() ? u"?"_s : first.album();
    m_year             = first.year() > 0 ? QString::number(first.year()) : QString{};
    m_country          = first.metaValue(u"ARTISTCOUNTRY"_s).split(u';').value(0).trimmed();

    // subheader: genres · ... | labels
    QStringList genres;
    QStringList labels;
    double ratingSum{0};
    int rated{0};
    for(const Track& t : m_tracks) {
        for(const QString& g : t.genres()) {
            if(!g.isEmpty() && !genres.contains(g)) {
                genres << g;
            }
        }
        for(const QString& key : {u"LABEL"_s, u"PUBLISHER"_s, u"ORGANIZATION"_s}) {
            for(const QString& l : t.metaValues(key)) {
                if(!l.isEmpty() && !labels.contains(l)) {
                    labels << l;
                }
            }
        }
        if(t.rating() > 0) {
            ratingSum += t.rating() * 5;
            ++rated;
        }
    }
    m_subheader   = genres + labels;
    m_genreCount  = static_cast<int>(genres.size());
    m_albumRating = rated > 0 ? ratingSum / rated : 0;

    // disc groups
    m_discs.clear();
    for(int i{0}; i < static_cast<int>(m_tracks.size()); ++i) {
        const QString disc = m_tracks[i].discNumber();
        if(m_discs.empty() || m_discs.back().first != disc) {
            m_discs.push_back({disc, {}});
        }
        m_discs.back().second.push_back(i);
    }
    if(m_discs.size() == 1) {
        m_discs.clear(); // single disc: no headers (showDiscHeader only for multi disc albums)
    }

    m_selected = -1;
    ++m_requestGeneration;
    m_scroll = m_scrollTarget = 0;
    requestArtwork();
    layoutMetrics();
    update();
}

void ExplorerWidget::requestArtwork()
{
    m_artwork = {};
    Track source;
    if(m_view == View::Album && !m_tracks.empty()) {
        source = m_tracks.front();
    }
    else if(!m_albums.empty()) {
        source = m_albums.back().tracks.front(); // newest album
    }
    updateColours();
    if(!source.isValid()) {
        return;
    }
    const int generation = m_requestGeneration;
    m_coverProvider->trackCoverOriginal(source).then(this, [this, generation](const QPixmap& pix) {
        if(generation != m_requestGeneration) {
            return;
        }
        m_artwork = pix;
        updateColours();
        update();
    });
}

void ExplorerWidget::requestThumb(int index)
{
    if(m_thumbRequests.contains(index) || index >= static_cast<int>(m_albums.size())) {
        return;
    }
    m_thumbRequests.insert(index);
    const int size       = static_cast<int>(std::max(64.0, m_thumb) * devicePixelRatioF());
    const int generation = m_requestGeneration;
    m_coverProvider->trackCoverThumbnailAsync(m_albums[index].tracks.front(), QSize{size, size})
        .then(this, [this, index, generation](const QPixmap& pix) {
            if(generation == m_requestGeneration) {
                m_thumbs.insert(index, pix);
                update();
            }
        });
}

// LibExplorerColors: derived from the primary colour of the shown artwork (or the now playing colour)
void ExplorerWidget::updateColours()
{
    const Palette& pal = m_theme->palette();
    QColor primary     = pal.p(u"row_nowplaying_bg"_s);
    // the playing album/artist keeps the now playing colour; anything else takes its artwork's primary colour
    const bool samePlaying = playingIndex() >= 0;
    if(!samePlaying && !m_artwork.isNull()) {
        if(const QColor c = m_theme->primaryColourFor(m_artwork.toImage()); c.isValid()) {
            primary = c;
        }
    }
    const bool stub = m_artwork.isNull() && !samePlaying;
    if(stub) {
        primary = QColor{230, 230, 230};
    }

    m_col.bg    = primary;
    m_col.light = luminance(m_col.bg) > 0.3219;
    primary     = tint(primary, m_col.light ? 10 : 5); // fullThemeColorChange
    m_col.bg    = primary;
    m_col.light = luminance(m_col.bg) > 0.3219;

    m_col.line         = m_col.light ? shade(primary, 20) : tint(primary, 20);
    m_col.text         = m_col.light ? QColor{60, 60, 60} : QColor{230, 230, 230};
    m_col.textHovered  = m_col.light ? QColor{0, 0, 0} : QColor{255, 255, 255};
    m_col.rowPlayingBg = stub ? tint(m_col.bg, 10) : tint(primary, 10);
    m_col.sideMarker   = stub ? QColor{120, 120, 120} : m_col.light ? tint(primary, 30) : tint(primary, 25);
    m_col.closeBg      = stub ? tint(m_col.bg, 10) : m_col.light ? shade(primary, 15) : tint(primary, 15);
    m_col.star         = pal.p(u"row_rating_color"_s, QColor{255, 170, 0});

    // Compact layout: the panel sits on the shared blurred backdrop, so its colours come from the
    // one glass palette instead of the shown artwork (which is what makes Library look red).
    if(m_theme->compactMode()) {
        const QColor accent = m_theme->compactAccent();
        m_col.bg            = Glass::hover();
        m_col.light         = false;
        m_col.line          = Glass::line();
        m_col.text          = Glass::text();
        m_col.textHovered   = Glass::text();
        m_col.rowPlayingBg  = Glass::rowAccent(accent);
        m_col.sideMarker    = accent;
        m_col.closeBg       = Glass::hover();
    }
}

void ExplorerWidget::layoutMetrics()
{
    const auto S = [this](double v) {
        return m_theme->scale(v);
    };
    m_margin = S(40);
    const QRectF explorer{0, m_margin, static_cast<double>(width()), height() - m_margin};
    const QRectF main = explorer.adjusted(m_margin, m_margin, -m_margin, -m_margin);

    // artwork: a square on the left, unless the panel is narrow (compactMode)
    const bool compact = main.width() < S(200) + S(30) + S(300) + S(70);
    const double art   = compact ? 0 : std::floor(std::min(explorer.width() / 2 - m_margin, main.height()));
    m_art              = QRectF{main.x(), main.y(), art, art};

    const double colX = compact ? main.x() + S(10) : art + S(30) + main.x();
    const double colW = compact ? main.width() - S(20) : explorer.width() - colX - S(70);
    m_column          = QRectF{colX, compact ? main.y() - S(20) : main.y(), colW, main.height()};

    const double fontSize = m_theme->hdQhd4k(12, 14, 14);
    const QFontMetricsF header{m_theme->font(u"Segoe UI"_s, u"Semibold"_s, fontSize + 6)};
    const QFontMetricsF main_{m_theme->font(u"Segoe UI"_s, {}, fontSize)};
    m_headerLine = header.height();
    m_sepPad     = std::ceil(m_headerLine / 4);
    m_headerY    = m_column.y() + S(20) - (compact ? S(20) : 0);
    m_infoY      = m_headerY + m_headerLine * 2 + m_sepPad * 2;
    m_infoH      = main_.height();
    const double subSep = m_view == View::Album ? m_infoY + m_infoH + m_sepPad : m_headerY + m_headerLine * 2 + m_sepPad;
    m_viewportY         = subSep + m_sepPad * 2;
    const double tabsH  = main_.height() * 1.6;
    m_tabsY             = m_column.bottom() - tabsH;
    m_viewportH         = m_tabsY - m_viewportY - m_sepPad * 2;

    m_trackH = main_.height() + S(2);
    m_discH  = m_trackH + S(4);

    // setAlbumGridMetrics: 2-3 rows of thumbnails that fit the viewport
    m_thumbGap          = S(25);
    m_thumbMargin       = S(10);
    const double textH  = main_.height() * 2;
    const double availW = m_column.width() - 2 * m_thumbMargin;
    const double availH = m_viewportH - 2 * m_thumbMargin;
    double best         = S(64);
    for(int rows{3}; rows >= 2; --rows) {
        const double byHeight = std::floor((availH - rows * textH - (rows - 1) * m_thumbGap) / rows);
        if(byHeight >= S(64)) {
            const int cols    = std::clamp(static_cast<int>((availW + m_thumbGap) / (byHeight + m_thumbGap)), 1, 10);
            const double byW  = (availW - (cols - 1) * m_thumbGap) / cols;
            best              = std::floor(std::max(S(64), std::min(byW, byHeight)));
            break;
        }
    }
    if(!qFuzzyCompare(best, m_thumb)) {
        m_thumbs.clear();
        m_thumbRequests.clear();
    }
    m_thumb       = best;
    m_gridColumns = std::clamp(static_cast<int>((availW + m_thumbGap) / (best + m_thumbGap)), 1, 10);
    m_gridRowH    = best + textH + m_thumbGap;

    m_closeRect = QRectF{m_column.right() - S(70), m_headerY - S(20), S(70), S(35)};
    buildRows();
}

void ExplorerWidget::buildRows()
{
    m_rows.clear();
    double y{0};
    if(m_view != View::Album) {
        return;
    }
    int discIndex{0};
    for(int i{0}; i < static_cast<int>(m_tracks.size()); ++i) {
        if(!m_discs.empty() && discIndex < static_cast<int>(m_discs.size()) && m_discs[discIndex].second.front() == i) {
            m_rows.push_back({true, discIndex, y, m_discH});
            y += m_discH;
            ++discIndex;
        }
        m_rows.push_back({false, i, y, m_trackH});
        y += m_trackH;
    }
}

double ExplorerWidget::contentHeight() const
{
    if(m_view == View::Album) {
        return m_rows.empty() ? 0 : m_rows.back().y + m_rows.back().h;
    }
    const int rows = (static_cast<int>(m_albums.size()) + m_gridColumns - 1) / m_gridColumns;
    return rows * m_gridRowH + m_thumbMargin;
}

void ExplorerWidget::setScroll(double value, bool animate)
{
    const double maxScroll = std::max(0.0, contentHeight() - m_viewportH);
    m_scrollTarget         = std::clamp(value, 0.0, maxScroll);
    if(!animate) {
        m_scrollAnim->stop();
        m_scroll = m_scrollTarget;
        update();
        return;
    }
    m_scrollAnim->stop();
    m_scrollAnim->setStartValue(m_scroll);
    m_scrollAnim->setEndValue(m_scrollTarget);
    m_scrollAnim->start();
}

bool ExplorerWidget::isPlaying(const Track& track) const
{
    const Track current = m_theme->track();
    return m_theme->isPlaying() && current.isValid() && current.id() == track.id();
}

int ExplorerWidget::playingIndex() const
{
    if(m_view == View::Album) {
        for(int i{0}; i < static_cast<int>(m_tracks.size()); ++i) {
            if(isPlaying(m_tracks[i])) {
                return i;
            }
        }
        return -1;
    }
    for(int i{0}; i < static_cast<int>(m_albums.size()); ++i) {
        if(std::ranges::any_of(m_albums[i].tracks, [this](const Track& t) { return isPlaying(t); })) {
            return i;
        }
    }
    return -1;
}

void ExplorerWidget::play(int trackIndex)
{
    if(trackIndex >= 0 && trackIndex < static_cast<int>(m_tracks.size())) {
        m_selection->startPlayback(m_tracks, trackIndex);
    }
}

void ExplorerWidget::openGridItem(int index)
{
    if(index >= 0 && index < static_cast<int>(m_albums.size())) {
        loadAlbum(m_albums[index].tracks);
    }
}

ExplorerWidget::Hit ExplorerWidget::hitTest(const QPointF& pos) const
{
    if(m_closeRect.contains(pos)) {
        return {Hit::Close};
    }
    if(m_tabArtist.contains(pos)) {
        return {Hit::TabArtist};
    }
    if(m_tabNow.contains(pos)) {
        return {Hit::TabNow};
    }
    const QFontMetricsF header{m_theme->font(u"Segoe UI"_s, u"Semibold"_s, m_theme->hdQhd4k(12, 14, 14) + 6)};
    if(QRectF{m_column.x(), m_headerY, header.horizontalAdvance(m_artist), m_headerLine}.contains(pos)) {
        return {Hit::Artist};
    }
    if(pos.y() < m_viewportY || pos.y() > m_viewportY + m_viewportH || pos.x() < m_column.x() - m_theme->scale(15)
       || pos.x() > m_column.right()) {
        return {};
    }
    const double y = pos.y() - m_viewportY + m_scroll;
    if(m_view == View::Album) {
        for(const Row& row : m_rows) {
            if(!row.disc && y >= row.y && y < row.y + row.h) {
                return {Hit::TrackRow, row.index};
            }
        }
        return {};
    }
    const int row = static_cast<int>(std::floor((y - m_thumbMargin) / m_gridRowH));
    const int col = static_cast<int>(std::floor((pos.x() - m_column.x() - m_thumbMargin + m_thumbGap / 2) / (m_thumb + m_thumbGap)));
    if(row < 0 || col < 0 || col >= m_gridColumns) {
        return {};
    }
    const int index = row * m_gridColumns + col;
    return index < static_cast<int>(m_albums.size()) ? Hit{Hit::AlbumItem, index} : Hit{};
}

// ---- painting ----------------------------------------------------------------------------------------

void ExplorerWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p{this};
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    // Compact layout: the same blurred cover as Lyrics and the other panels.
    if(m_theme->compactMode()) {
        m_theme->backdrop()->paint(p, this);
    }
    else {
        p.fillRect(rect(), m_col.bg);
    }

    // artwork (cropped to a square, like the main album art)
    if(m_art.width() > 0) {
        if(!m_artwork.isNull()) {
            const QSizeF src  = m_artwork.size();
            const double side = std::min(src.width(), src.height());
            p.drawPixmap(m_art, m_artwork, QRectF{(src.width() - side) / 2, (src.height() - side) / 2, side, side});
        }
        else {
            p.fillRect(m_art, tint(m_col.bg, 10));
            p.setFont(m_theme->symbols(m_art.width() * 0.2));
            p.setPen(m_theme->compactMode() ? Glass::mutedText() : m_col.text);
            p.drawText(m_art, Qt::AlignCenter, QString{QChar{0xF001}});
        }
    }

    paintHeader(p);
    p.save();
    p.setClipRect(QRectF{m_column.x() - m_theme->scale(15), m_viewportY, m_column.width() + m_theme->scale(22), m_viewportH});
    if(m_view == View::Album) {
        paintAlbumRows(p);
    }
    else {
        paintAlbumGrid(p);
    }
    p.restore();

    // scrollbar
    const double contentH = contentHeight();
    if(contentH > m_viewportH && underMouse()) {
        const double thumbH = std::max(m_theme->scale(20), m_viewportH * m_viewportH / contentH);
        const double thumbY = m_viewportY + (m_viewportH - thumbH) * (m_scroll / (contentH - m_viewportH));
        QColor c            = m_col.textHovered;
        if(m_theme->compactMode()) {
            c = Glass::scrollbar();
        }
        else {
            c.setAlphaF(0.35F);
        }
        p.fillRect(QRectF{m_column.right() + m_theme->scale(14), thumbY, m_theme->scale(5), thumbH}, c);
    }
    paintTabs(p);
}

void ExplorerWidget::paintStars(QPainter& p, double rating, const QFont& font, double x, double y, double size)
{
    p.setFont(font);
    for(int i{0}; i < 5; ++i) {
        const QRectF r{x + i * (size - m_theme->scale(2)), y, size, size};
        QColor c = m_col.star;
        if(i >= std::ceil(rating)) {
            c.setAlphaF(0.25F);
        }
        p.setPen(QColor{0, 0, 0, 100});
        p.drawText(r.translated(1, 1), Qt::AlignCenter, QString{SymStar});
        p.setPen(c);
        p.drawText(r, Qt::AlignCenter, QString{SymStar});
    }
}

void ExplorerWidget::paintHeader(QPainter& p)
{
    const double fontSize = m_theme->hdQhd4k(12, 14, 14);
    const QFont header    = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, fontSize + 6);
    const QFont mainFont  = m_theme->font(u"Segoe UI"_s, {}, fontSize);
    const QFontMetricsF hfm{header};
    const QFontMetricsF mfm{mainFont};

    // close button
    if(m_hover.kind == Hit::Close) {
        p.fillRect(m_closeRect, m_col.closeBg);
    }
    p.setFont(m_theme->symbols(fontSize + 6));
    p.setPen(m_col.textHovered);
    p.drawText(m_closeRect, Qt::AlignCenter, QString{SymClose});

    const double rightW = m_view == View::Album
                            ? std::max({hfm.horizontalAdvance(m_year) + m_theme->scale(6),
                                        mfm.horizontalAdvance(u"0:00:00"_s) + m_theme->scale(4)})
                            : 0;
    const double durationX = m_column.right() - rightW;

    // artist (+ flag)
    p.setFont(header);
    p.setPen(m_hover.kind == Hit::Artist ? m_col.textHovered : m_col.text);
    const double artistMax = m_closeRect.left() - m_column.x() - m_headerLine;
    const QString artist   = hfm.elidedText(m_artist, Qt::ElideRight, artistMax);
    p.drawText(QRectF{m_column.x(), m_headerY, artistMax, m_headerLine}, Qt::AlignLeft | Qt::AlignVCenter, artist);
    const double artistW = hfm.horizontalAdvance(artist);
    if(m_hover.kind == Hit::Artist) {
        p.drawLine(QPointF{m_column.x(), m_headerY + m_headerLine}, QPointF{m_column.x() + artistW, m_headerY + m_headerLine});
    }
    if(const QString flag = GeorgiaTheme::countryFlagPath(m_country); !flag.isEmpty()) {
        const QImage img{flag};
        const double size = m_headerLine * 0.85;
        const double fh   = size * img.height() / std::max(1, img.width());
        p.drawImage(QRectF{m_column.x() + artistW + m_theme->scale(10), m_headerY + (m_headerLine - fh) / 2, size, fh}, img);
    }

    const double line2 = m_headerY + m_headerLine;
    p.setPen(m_col.text);
    if(m_view == View::Album) {
        // album + rating + year
        const double ratingW = m_albumRating > 0 ? m_headerLine * 5 : 0;
        const QString album  = hfm.elidedText(m_album, Qt::ElideRight, durationX - m_column.x() - ratingW);
        p.drawText(QRectF{m_column.x(), line2, durationX - m_column.x(), m_headerLine}, Qt::AlignLeft | Qt::AlignVCenter, album);
        if(m_albumRating > 0) {
            paintStars(p, m_albumRating, m_theme->symbols(fontSize + 10),
                       m_column.x() + hfm.horizontalAdvance(album) + m_theme->scale(5), line2, m_headerLine);
        }
        p.setFont(header);
        p.setPen(m_col.text);
        p.drawText(QRectF{durationX, line2, rightW, m_headerLine}, Qt::AlignRight | Qt::AlignVCenter, m_year);
    }
    else {
        // album summary
        int trackCount{0};
        uint64_t length{0};
        for(const AlbumEntry& a : m_albums) {
            trackCount += static_cast<int>(a.tracks.size());
            for(const Track& t : a.tracks) {
                length += t.duration();
            }
        }
        const QString summary = u"%1 Album%2 | %3 Track%4 | %5"_s.arg(m_albums.size())
                                    .arg(m_albums.size() == 1 ? u""_s : u"s"_s)
                                    .arg(trackCount)
                                    .arg(trackCount == 1 ? u""_s : u"s"_s)
                                    .arg(formatDuration(length));
        p.drawText(QRectF{m_column.x(), line2, m_column.width(), m_headerLine}, Qt::AlignLeft | Qt::AlignVCenter,
                   hfm.elidedText(summary, Qt::ElideRight, m_column.width()));
    }

    // separator
    const double sep1 = line2 + m_headerLine + m_sepPad;
    p.setPen(QPen{m_col.line, 1});
    p.drawLine(QPointF{m_column.x(), sep1}, QPointF{m_column.right(), sep1});

    if(m_view != View::Album) {
        return;
    }
    // subheader: genre · genre | label  ...  album length
    p.setFont(mainFont);
    p.setPen(m_col.text);
    QString info;
    for(int i{0}; i < m_subheader.size(); ++i) {
        if(i > 0) {
            info += (i == m_genreCount) ? u" | "_s : u" · "_s;
        }
        info += m_subheader.at(i);
    }
    uint64_t length{0};
    for(const Track& t : m_tracks) {
        length += t.duration();
    }
    p.drawText(QRectF{m_column.x(), m_infoY, durationX - m_column.x() - m_headerLine / 2, m_infoH},
               Qt::AlignLeft | Qt::AlignVCenter, mfm.elidedText(info, Qt::ElideRight, durationX - m_column.x() - m_headerLine / 2));
    p.drawText(QRectF{durationX, m_infoY, rightW, m_infoH}, Qt::AlignRight | Qt::AlignVCenter, formatDuration(length));
    const double sep2 = m_infoY + m_infoH + m_sepPad;
    p.setPen(QPen{m_col.line, 1});
    p.drawLine(QPointF{m_column.x(), sep2}, QPointF{m_column.right(), sep2});
}

void ExplorerWidget::paintAlbumRows(QPainter& p)
{
    const double fontSize = m_theme->hdQhd4k(12, 14, 14);
    const QFont mainFont  = m_theme->font(u"Segoe UI"_s, {}, fontSize);
    const QFontMetricsF fm{mainFont};
    const double left   = m_column.x() - m_theme->scale(15);
    const double offset = m_theme->scale(15);
    const double fullW  = m_column.width() + m_theme->scale(22);
    const double durW   = fm.horizontalAdvance(u"0:00:00"_s) + m_theme->scale(4);
    const double durX   = m_column.right() - durW;
    const double starsW = 5 * m_theme->scale(15) + m_theme->scale(10);
    const int playing   = playingIndex();
    const QString artist = m_artist;
    p.setFont(mainFont);

    for(const Row& row : m_rows) {
        const double y = m_viewportY + row.y - m_scroll;
        if(y + row.h < m_viewportY || y > m_viewportY + m_viewportH) {
            continue;
        }
        if(row.disc) {
            const auto& [disc, indices] = m_discs[row.index];
            uint64_t length{0};
            for(const int i : indices) {
                length += m_tracks[i].duration();
            }
            p.setPen(m_col.text);
            p.drawText(QRectF{left + offset, y, m_column.width(), row.h}, Qt::AlignLeft | Qt::AlignVCenter,
                       u"Disc "_s + (disc.isEmpty() ? QString::number(row.index + 1) : disc));
            p.drawText(QRectF{left + offset, y, m_column.width(), row.h}, Qt::AlignRight | Qt::AlignVCenter,
                       u"%1 Track%2 - %3"_s.arg(indices.size()).arg(indices.size() == 1 ? u""_s : u"s"_s).arg(formatDuration(length)));
            p.setPen(QPen{m_col.line, 1});
            p.drawLine(QPointF{left + offset, y + row.h - 0.5}, QPointF{left + offset + m_column.width(), y + row.h - 0.5});
            continue;
        }

        const Track& t      = m_tracks[row.index];
        const bool isPlay   = row.index == playing;
        const bool selected = row.index == m_selected;
        const bool hovered  = m_hover.kind == Hit::TrackRow && m_hover.index == row.index;
        const QColor colour = (isPlay || selected || hovered) ? m_col.textHovered : m_col.text;
        const QRectF full{left, y, fullW, row.h};

        if(selected && !isPlay) {
            p.setPen(QPen{m_col.line, 1});
            p.setBrush(Qt::NoBrush);
            p.drawRect(full.adjusted(0.5, 0.5, -1.5, -0.5));
            p.fillRect(QRectF{left, y, m_theme->scale(8), row.h}, m_col.sideMarker);
        }
        if(isPlay) {
            p.fillRect(full, m_col.rowPlayingBg);
            p.fillRect(QRectF{left, y, m_theme->scale(8), row.h}, m_col.sideMarker);
            p.setFont(m_theme->symbols(fontSize + 1));
            p.setPen(colour);
            p.drawText(QRectF{left + offset, y, m_theme->scale(20), row.h}, Qt::AlignCenter,
                       QString{m_theme->player()->playState() == Player::PlayState::Paused ? SymPause : SymPlay});
            p.setFont(mainFont);
        }

        // rating stars (only when rated; showTrackRatingGrid is off by default)
        if(t.rating() > 0) {
            paintStars(p, t.rating() * 5, m_theme->symbols(fontSize + 2), durX - m_theme->scale(10) - starsW, y,
                       m_theme->scale(15));
            p.setFont(mainFont);
        }

        const QString number = t.trackNumber().isEmpty() ? QString{} : t.trackNumber().rightJustified(2, u'0') + u". "_s;
        QString title         = (isPlay ? u"      "_s : number) + t.effectiveTitle();
        if(!t.artist().isEmpty() && t.artist().compare(artist, Qt::CaseInsensitive) != 0) {
            title += u" · "_s + t.artist(); // showDifferentArtist
        }
        const double titleW = durX - starsW - m_theme->scale(20) - (left + offset);
        p.setPen(colour);
        p.drawText(QRectF{left + offset, y, titleW, row.h}, Qt::AlignLeft | Qt::AlignVCenter,
                   fm.elidedText(title, Qt::ElideRight, titleW));
        p.drawText(QRectF{durX, y, durW, row.h}, Qt::AlignRight | Qt::AlignVCenter, formatDuration(t.duration()));
    }
}

void ExplorerWidget::paintAlbumGrid(QPainter& p)
{
    const double fontSize = m_theme->hdQhd4k(12, 14, 14);
    const QFont mainFont  = m_theme->font(u"Segoe UI"_s, {}, fontSize);
    const QFontMetricsF fm{mainFont};
    const int playing = playingIndex();
    const int count   = static_cast<int>(m_albums.size());
    p.setFont(mainFont);

    const int firstRow = std::max(0, static_cast<int>(std::floor(m_scroll / m_gridRowH)));
    for(int i{firstRow * m_gridColumns}; i < count; ++i) {
        const int row  = i / m_gridColumns;
        const int col  = i % m_gridColumns;
        const double x = m_column.x() + m_thumbMargin + col * (m_thumb + m_thumbGap);
        const double y = m_viewportY + m_thumbMargin + row * m_gridRowH - m_scroll;
        if(y > m_viewportY + m_viewportH) {
            break;
        }
        const AlbumEntry& album = m_albums[i];
        const bool isPlay       = i == playing;
        const bool selected     = i == m_selected;
        const bool hovered      = m_hover.kind == Hit::AlbumItem && m_hover.index == i;

        if(isPlay || selected) {
            p.fillRect(QRectF{x - m_thumbMargin, y - m_thumbMargin, m_thumb + 2 * m_thumbMargin, m_gridRowH}, m_col.rowPlayingBg);
        }
        const QRectF img{x, y, m_thumb, m_thumb};
        if(const auto it = m_thumbs.constFind(i); it != m_thumbs.cend() && !it->isNull()) {
            const QSizeF src  = it->size();
            const double side = std::min(src.width(), src.height());
            p.drawPixmap(img, *it, QRectF{(src.width() - side) / 2, (src.height() - side) / 2, side, side});
        }
        else {
            requestThumb(i);
            p.fillRect(img, tint(m_col.bg, 10));
            p.setFont(m_theme->symbols(m_thumb * 0.3));
            p.setPen(m_theme->compactMode() ? Glass::mutedText() : m_col.text);
            p.drawText(img, Qt::AlignCenter, QString{QChar{0xF001}});
            p.setFont(mainFont);
        }
        if(hovered) {
            p.setPen(QPen{m_col.textHovered, 1});
            p.setBrush(Qt::NoBrush);
            p.drawRect(img.adjusted(-0.5, -0.5, 0.5, 0.5));
        }
        // "YYYY - Album" below the thumbnail (explorerAlbumYearType default)
        const QString text = album.year.isEmpty() ? album.title : album.year + u" - "_s + album.title;
        p.setPen((isPlay || selected || hovered) ? m_col.textHovered : m_col.text);
        p.drawText(QRectF{x, y + m_thumb + m_theme->scale(4), m_thumb, fm.height()}, Qt::AlignHCenter | Qt::AlignVCenter,
                   fm.elidedText(text, Qt::ElideRight, m_thumb));
        QColor sub = m_col.text;
        sub.setAlphaF(0.7F);
        p.setPen(sub);
        p.drawText(QRectF{x, y + m_thumb + m_theme->scale(6) + fm.height(), m_thumb, fm.height()},
                   Qt::AlignHCenter | Qt::AlignVCenter,
                   u"%1 Track%2"_s.arg(album.tracks.size()).arg(album.tracks.size() == 1 ? u""_s : u"s"_s));
    }
}

void ExplorerWidget::paintTabs(QPainter& p)
{
    const double fontSize = m_theme->hdQhd4k(12, 14, 14);
    const QFont mainFont  = m_theme->font(u"Segoe UI"_s, {}, fontSize);
    const QFontMetricsF fm{mainFont};
    p.setPen(QPen{m_col.line, 1});
    p.drawLine(QPointF{m_column.x(), m_tabsY}, QPointF{m_column.right(), m_tabsY});

    const double h  = m_column.bottom() - m_tabsY;
    double x        = m_column.x();
    const auto draw = [&](const QString& text, Hit::Kind kind, QRectF& rect, bool enabled) {
        rect = {};
        if(!enabled) {
            return;
        }
        const double w = fm.horizontalAdvance(text);
        rect           = QRectF{x, m_tabsY, w, h};
        const bool hov = m_hover.kind == kind;
        p.setFont(mainFont);
        p.setPen(hov ? m_col.textHovered : m_col.text);
        p.drawText(rect, Qt::AlignCenter, text);
        if(hov) {
            p.drawLine(QPointF{x, m_tabsY + h * 0.8}, QPointF{x + w, m_tabsY + h * 0.8});
        }
        x += w + m_theme->scale(30);
    };
    draw(u"Artist"_s, Hit::TabArtist, m_tabArtist, m_view == View::Album);
    const Track now  = m_theme->track();
    const bool isNow = m_view == View::Album && std::ranges::any_of(m_tracks, [this](const Track& t) { return isPlaying(t); });
    draw(u"Now Playing"_s, Hit::TabNow, m_tabNow, now.isValid() && m_theme->isPlaying() && !isNow);
}

// ---- events ------------------------------------------------------------------------------------------

void ExplorerWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    layoutMetrics();
    setScroll(m_scroll, false);
}

void ExplorerWidget::wheelEvent(QWheelEvent* event)
{
    const double step = m_view == View::Album ? m_trackH * 3 : m_gridRowH * 0.5;
    setScroll(m_scrollTarget - event->angleDelta().y() / 120.0 * step, true);
    event->accept();
}

void ExplorerWidget::mousePressEvent(QMouseEvent* event)
{
    setFocus(Qt::MouseFocusReason);
    if(event->button() == Qt::BackButton) {
        if(m_view == View::Album) {
            loadArtist(m_artist);
        }
        return;
    }
    if(event->button() != Qt::LeftButton) {
        return;
    }
    const Hit hit = hitTest(event->position());
    switch(hit.kind) {
        case Hit::Close:
            emit closeRequested();
            break;
        case Hit::Artist:
        case Hit::TabArtist:
            loadArtist(m_artist);
            break;
        case Hit::TabNow:
            showNowPlaying(true);
            break;
        case Hit::AlbumItem:
            openGridItem(hit.index);
            break;
        case Hit::TrackRow: {
            m_selected = hit.index;
            TrackSelection selection;
            selection.tracks.push_back(m_tracks[hit.index]);
            m_selection->changeSelectedTracks(m_context, selection);
            update();
            break;
        }
        case Hit::None:
            break;
    }
}

void ExplorerWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    const Hit hit = hitTest(event->position());
    if(hit.kind == Hit::TrackRow && event->button() == Qt::LeftButton) {
        play(hit.index);
    }
}

void ExplorerWidget::mouseMoveEvent(QMouseEvent* event)
{
    const Hit hit = hitTest(event->position());
    if(hit.kind != m_hover.kind || hit.index != m_hover.index) {
        m_hover = hit;
        setCursor((hit.kind == Hit::None || hit.kind == Hit::TrackRow) ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update();
    }
}

void ExplorerWidget::leaveEvent(QEvent* event)
{
    m_hover = {};
    update();
    QWidget::leaveEvent(event);
}

void ExplorerWidget::keyPressEvent(QKeyEvent* event)
{
    switch(event->key()) {
        case Qt::Key_Escape:
            emit closeRequested();
            return;
        case Qt::Key_Backspace:
            if(m_view == View::Album) {
                loadArtist(m_artist);
            }
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if(m_view == View::Album) {
                play(std::max(0, m_selected));
            }
            else {
                openGridItem(std::max(0, m_selected));
            }
            return;
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_Left:
        case Qt::Key_Right: {
            const int count = m_view == View::Album ? static_cast<int>(m_tracks.size()) : static_cast<int>(m_albums.size());
            if(count == 0) {
                return;
            }
            const int stepV = m_view == View::Album ? 1 : m_gridColumns;
            int delta{0};
            if(event->key() == Qt::Key_Up) {
                delta = -stepV;
            }
            else if(event->key() == Qt::Key_Down) {
                delta = stepV;
            }
            else if(m_view == View::Artist) {
                delta = event->key() == Qt::Key_Left ? -1 : 1;
            }
            m_selected = std::clamp(m_selected < 0 ? 0 : m_selected + delta, 0, count - 1);
            // keep the selection visible
            double top{0};
            double h{0};
            if(m_view == View::Album) {
                for(const Row& row : m_rows) {
                    if(!row.disc && row.index == m_selected) {
                        top = row.y;
                        h   = row.h;
                    }
                }
            }
            else {
                top = (m_selected / m_gridColumns) * m_gridRowH;
                h   = m_gridRowH;
            }
            if(top < m_scrollTarget) {
                setScroll(top, true);
            }
            else if(top + h > m_scrollTarget + m_viewportH) {
                setScroll(top + h - m_viewportH, true);
            }
            update();
            return;
        }
        default:
            QWidget::keyPressEvent(event);
    }
}

void ExplorerWidget::contextMenuEvent(QContextMenuEvent* event)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const Hit hit = hitTest(event->pos());
    TrackList tracks;
    if(hit.kind == Hit::TrackRow) {
        m_selected = hit.index;
        tracks.push_back(m_tracks[hit.index]);
        QObject::connect(menu->addAction(tr("Play")), &QAction::triggered, this, [this, i = hit.index]() { play(i); });
    }
    else if(hit.kind == Hit::AlbumItem) {
        m_selected = hit.index;
        tracks     = m_albums[hit.index].tracks;
        QObject::connect(menu->addAction(tr("Open album")), &QAction::triggered, this,
                         [this, i = hit.index]() { openGridItem(i); });
        QObject::connect(menu->addAction(tr("Play")), &QAction::triggered, this,
                         [this, tracks]() { m_selection->startPlayback(tracks, 0); });
    }
    else if(m_view == View::Album) {
        tracks = m_tracks;
        QObject::connect(menu->addAction(tr("Play album")), &QAction::triggered, this, [this]() { play(0); });
    }
    if(!tracks.empty()) {
        TrackSelection selection;
        selection.tracks = tracks;
        m_selection->changeSelectedTracks(m_context, selection);
        menu->addSeparator();
        m_selection->addTrackPlaylistContextMenu(menu);
        m_selection->addTrackQueueContextMenu(menu);
        menu->addSeparator();
        m_selection->addTrackContextMenu(menu, m_context);
        menu->addSeparator();
    }
    if(m_view == View::Album) {
        QObject::connect(menu->addAction(tr("Show artist")), &QAction::triggered, this, [this]() { loadArtist(m_artist); });
    }
    QObject::connect(menu->addAction(tr("Close Library Explorer")), &QAction::triggered, this, &ExplorerWidget::closeRequested);
    update();
    menu->popup(event->globalPos());
}
} // namespace Fooyin::Georgia
