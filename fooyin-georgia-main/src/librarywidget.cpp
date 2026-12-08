#include "librarywidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"
#include "glassstyle.h"

#include <utils/settings/settingsmanager.h>

#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <gui/coverprovider.h>
#include <gui/trackselectioncontroller.h>
#include <utils/actions/widgetcontext.h>

#include <QActionGroup>
#include <QCollator>
#include <QColor>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QEvent>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMap>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPoint>
#include <QPointF>
#include <QRegularExpression>
#include <QShowEvent>
#include <QStringList>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace Qt::StringLiterals;

namespace {
const QString PlusLarge{QChar{0xE109}};  // RebornSymbols.PlusLarge (Segoe UI Symbol)
const QString MinusLarge{QChar{0xE108}}; // RebornSymbols.MinusLarge

QString orUnknown(const QString& value)
{
    return value.trimmed().isEmpty() ? u"?"_s : value;
}
} // namespace

namespace Fooyin::Georgia {
LibraryWidget::LibraryWidget(GeorgiaTheme* theme, MusicLibrary* library, TrackSelectionController* selection,
                             CoverRepository* covers, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
    , m_library{library}
    , m_selection{selection}
    , m_context{new WidgetContext(this, Context{Id{"Georgia.Library"}.append(id())}, this)}
    , m_search{new QLineEdit(this)}
    , m_coverProvider{new CoverProvider(covers, this)}
{
    m_coverProvider->setUsePlaceholder(false);
    m_grid = m_theme->settings()->fileValue(u"Georgia/LibraryGrid"_s, true).toBool();
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_search->setPlaceholderText(tr("Search"));
    m_search->setClearButtonEnabled(true);
    m_search->setFrame(false);
    // The search box gets the focus as soon as the page opens (showEvent), which is what makes typing
    // work straight away. While it has the focus the browsing keys (arrows, Enter, Escape) still have
    // to reach the list, so its events are filtered below.
    m_search->installEventFilter(this);
    // 6в: the timer is a member, because revealing an artist or an album has to stop it: its pending
    // rebuild would otherwise run after the reveal and drop the node that was just selected.
    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(true);
    m_searchTimer->setInterval(250);
    QObject::connect(m_search, &QLineEdit::textChanged, m_searchTimer, qOverload<>(&QTimer::start));
    QObject::connect(m_searchTimer, &QTimer::timeout, this, &LibraryWidget::rebuild);

    m_scrollAnim = new QVariantAnimation(this);
    m_scrollAnim->setDuration(300);
    m_scrollAnim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_scrollAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_scroll = v.toDouble();
        update();
    });

    const auto reloadLater = [this]() { QTimer::singleShot(0, this, &LibraryWidget::reload); };
    QObject::connect(m_library, &MusicLibrary::tracksLoaded, this, reloadLater);
    QObject::connect(m_library, &MusicLibrary::tracksAdded, this, reloadLater);
    QObject::connect(m_library, &MusicLibrary::tracksDeleted, this, reloadLater);
    QObject::connect(m_library, &MusicLibrary::tracksMetadataChanged, this, reloadLater);
    // The search box takes its colours from the panel: on the compact backdrop it has no fill of its
    // own, light text and the shared divider colour underneath.
    const auto applySearchPalette = [this]() {
        const Palette& pal = m_theme->palette();
        QPalette qp        = m_search->palette();
        if(m_theme->compactMode()) {
            qp.setColor(QPalette::Base, Qt::transparent);
            qp.setColor(QPalette::Text, Glass::text());
            QColor placeholder = Glass::secondaryText();
            placeholder.setAlphaF(0.6F);
            qp.setColor(QPalette::PlaceholderText, placeholder);
        }
        else {
            qp.setColor(QPalette::Base, pal.l(u"bg"_s, pal.p(u"bg"_s)));
            qp.setColor(QPalette::Text, pal.l(u"search"_s, pal.p(u"row_title_normal"_s)));
            QColor placeholder = pal.l(u"search"_s, pal.p(u"row_title_normal"_s));
            placeholder.setAlphaF(0.6F);
            qp.setColor(QPalette::PlaceholderText, placeholder);
        }
        m_search->setPalette(qp);
    };
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, [this, applySearchPalette]() {
        applySearchPalette();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, [this, applySearchPalette]() {
        applySearchPalette();
        update();
    });
    // the backdrop crossfades on a track change: repaint with it, like the other panels do
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));
    applySearchPalette();
    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, [this]() {
        m_playingId = m_theme->track().isValid() ? m_theme->track().id() : -1;
        update();
    });
    m_search->setFont(m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14)));

    reload();
}

LibraryWidget::~LibraryWidget() = default;

QString LibraryWidget::name() const
{
    return u"Georgia Library"_s;
}

QString LibraryWidget::layoutName() const
{
    return u"GeorgiaLibrary"_s;
}

void LibraryWidget::saveLayoutData(QJsonObject& layout)
{
    layout["View"_L1] = static_cast<int>(m_view);
}

void LibraryWidget::loadLayoutData(const QJsonObject& layout)
{
    m_view = static_cast<View>(std::clamp(layout.value("View"_L1).toInt(0), 0, 6));
    rebuild();
}

// * 6в: the compact lower bar links into the library * //
// Putting text in the search box is the panel's own filter, so a reveal is "type the artist / the
// album into the search box and open the node": the album grid then holds exactly the matching
// albums and the tree holds the matching nodes. The search box's debounce timer is stopped and the
// rebuild is done right here, because a rebuild that ran afterwards would clear m_selected and drop
// the row the reveal has just selected.
void LibraryWidget::applyRevealFilter(const QString& text)
{
    if(m_searchTimer) {
        m_searchTimer->stop();
    }
    if(m_search->text() == text) {
        rebuild(); // the text did not change, so textChanged will not fire: rebuild by hand
        return;
    }
    m_search->setText(text); // this restarts the timer through textChanged ...
    if(m_searchTimer) {
        m_searchTimer->stop(); // ... so it is stopped again before the synchronous rebuild below
    }
    rebuild();
}

// The leaf node of this track, or nullptr when the current filter does not contain it. m_tracks holds
// the whole library (reload), while the filter only leaves out nodes, so the index stays valid.
LibraryWidget::Node* LibraryWidget::nodeForTrack(const Track& track) const
{
    if(!m_root || !track.isValid()) {
        return nullptr;
    }
    int index{-1};
    for(int i{0}; i < static_cast<int>(m_tracks.size()); ++i) {
        if(m_tracks[i].id() == track.id()) {
            index = i;
            break;
        }
    }
    if(index < 0) {
        return nullptr;
    }
    std::function<Node*(Node*)> find = [&](Node* node) -> Node* {
        if(node->leaf) {
            return std::ranges::find(node->tracks, index) != node->tracks.end() ? node : nullptr;
        }
        for(auto& child : node->children) {
            if(Node* hit = find(child.get()); hit) {
                return hit;
            }
        }
        return nullptr;
    };
    return find(m_root.get());
}

// Open the node and every node above it, then rebuild the visible row list.
void LibraryWidget::expandTo(Node* node)
{
    for(Node* n = node; n; n = n->parent) {
        n->expanded = true;
    }
    flatten();
}

// Bring a row of the tree list on screen (the tree list, not the grid: the grid scrolls by cells).
void LibraryWidget::scrollToRow(Node* node)
{
    if(!node) {
        return;
    }
    const auto it = std::ranges::find(m_rows, node);
    if(it == m_rows.end()) {
        return;
    }
    const int index    = static_cast<int>(std::distance(m_rows.begin(), it));
    const double viewH = height() - searchHeight();
    const double y     = index * rowHeight();
    if(y < m_scroll) {
        setScroll(y, false);
    }
    else if(y + rowHeight() > m_scroll + viewH) {
        setScroll(y + rowHeight() - viewH, false);
    }
}

// 6в: the artist line of the compact lower bar. The lower bar shows the track's artists, but the panel
// may group by album artist, so both names are tried: the filter uses the first artist (it is a
// substring of the search haystack, unlike the joined "A, B" display string) and every node carrying
// either name is expanded, which is what lists the artist's albums in the tree.
void LibraryWidget::revealArtist(const Track& track)
{
    if(!track.isValid()) {
        return;
    }
    const QString shown  = track.artists().isEmpty() ? QString{} : track.artists().front().trimmed();
    const QString album  = track.effectiveAlbumArtist().trimmed();
    const QString filter = !shown.isEmpty() ? shown : album;
    if(filter.isEmpty()) {
        return;
    }
    applyRevealFilter(filter);

    QStringList names;
    if(!shown.isEmpty()) {
        names << shown << orUnknown(shown);
    }
    else {
        // The lower bar falls back to the album artist when a track has no artist tag, and the Artist
        // view files such a track under "?" (orUnknown): that node is the one to open then.
        names << orUnknown(QString{});
    }
    if(!album.isEmpty()) {
        names << album << orUnknown(album);
    }
    // Prefer a node named exactly like the artist (the Artist / Album Artist views). The other views
    // name their first level differently ("Album - Artist", a genre, a year, a label), so as a fallback
    // the first node whose name merely contains the artist is opened instead; failing both, the filter
    // alone still narrows the panel to this artist.
    Node* exact{nullptr};
    Node* partial{nullptr};
    std::function<void(Node*)> findMatch = [&](Node* node) {
        if(!node->leaf) {
            for(const QString& name : names) {
                if(node->name.compare(name, Qt::CaseInsensitive) == 0 && !exact) {
                    exact = node;
                }
                else if(!partial && node->name.contains(name, Qt::CaseInsensitive)) {
                    partial = node;
                }
            }
        }
        for(auto& child : node->children) {
            findMatch(child.get());
        }
    };
    if(m_root) {
        findMatch(m_root.get());
    }
    if(Node* first = exact ? exact : partial) {
        expandTo(first);
        if(!m_grid) {
            scrollToRow(first);
        }
    }
    if(m_grid) {
        setScroll(0, false); // the grid starts with the first of the artist's albums
    }
    update();
}

// 6в: the track title of the compact lower bar. The search box is set to the album name, so the panel
// narrows to that album; the album's node is then opened and the track's own row is selected and
// scrolled to - that is the album's track list with the current track highlighted.
// The album grid has no per-track rows at all (it is a grid of albums, and clicking one opens the
// Library Explorer), so the only view that can show an album's track list is the tree: the reveal
// switches to it for this session when the grid is on. The saved preference is deliberately left
// alone, so the grid comes back on the next start; switching back by hand also still works.
void LibraryWidget::revealAlbum(const Track& track)
{
    if(!track.isValid()) {
        return;
    }
    // An untagged album cannot be filtered for, so the track's own title is used: the panel still
    // narrows to this track and its node is still found below.
    const QString album  = track.album().trimmed();
    const QString filter = !album.isEmpty() ? album : track.effectiveTitle().trimmed();
    if(filter.isEmpty()) {
        return;
    }
    applyRevealFilter(filter);

    // Open the album node (the leaf's parent in every view), so its track rows are in the row list.
    Node* leaf = nodeForTrack(track);
    if(leaf) {
        if(m_grid) {
            m_grid = false; // the track list only exists in the tree; the setting itself is untouched
        }
        expandTo(leaf->parent); // opens the album and rebuilds the row list in the current view
        select(leaf);           // marks the row and hands the track to fooyin's selection
        scrollToRow(leaf);
    }
    update();
}

// row.h = CalcTextHeight + SCALE(verticalPad 5)
int LibraryWidget::rowHeight() const
{
    const QFont font = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14));
    return static_cast<int>(std::round(QFontMetricsF{font}.height() + m_theme->scale(5)));
}

int LibraryWidget::searchHeight() const
{
    return rowHeight() + m_theme->scaleI(14);
}

void LibraryWidget::resizeEvent(QResizeEvent* event)
{
    FyWidget::resizeEvent(event);
    const int margin = m_theme->scaleI(20);
    m_search->setGeometry(margin, m_theme->scaleI(6), width() - margin * 2, rowHeight());
}

void LibraryWidget::showEvent(QShowEvent* event)
{
    FyWidget::showEvent(event);
    // 6б: typing must filter straight away when the Library section opens. The panel is a custom
    // drawn widget and does not hand the keyboard to the search box on its own, so the box takes the
    // focus when the page is shown (once the layout has given it its final geometry).
    QTimer::singleShot(0, this, [this]() {
        if(isVisible()) {
            m_search->setFocus(Qt::OtherFocusReason);
        }
    });
}

// The search box keeps the focus while the page is open, so the list's own keys have to be taken from
// it: Up/Down browse the list and Escape clears the filter. Left/Right stay in the box (they move the
// caret through the typed text) and so does everything typed. Up/Down do nothing in a QLineEdit, so
// nothing useful is taken away.
bool LibraryWidget::eventFilter(QObject* watched, QEvent* event)
{
    if(watched == m_search && event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        switch(key->key()) {
            case Qt::Key_Up:
            case Qt::Key_Down:
                // Browse the list without leaving the box, so typing can continue straight away.
                keyPressEvent(key);
                return true;
            case Qt::Key_Escape:
                if(!m_search->text().isEmpty()) {
                    m_search->clear(); // the search timer rebuilds the tree
                    return true;
                }
                break;
            default:
                break;
        }
    }
    return FyWidget::eventFilter(watched, event);
}

void LibraryWidget::reload()
{
    m_tracks = m_library->tracks();
    rebuild();
}

// The default views of Georgia's library (lib-panel.js getViews)
QStringList LibraryWidget::pathFor(const Track& t) const
{
    switch(m_view) {
        case View::AlbumArtist:
            return {orUnknown(t.effectiveAlbumArtist()), orUnknown(t.album())};
        case View::AlbumArtistAlbum:
            return {orUnknown(t.effectiveAlbumArtist()) + u" - "_s + orUnknown(t.album())};
        case View::Album:
            return {orUnknown(t.album()) + u" - "_s + orUnknown(t.effectiveAlbumArtist())};
        case View::Genre:
            return {orUnknown(t.genres().isEmpty() ? QString{} : t.genres().front()),
                    orUnknown(t.effectiveAlbumArtist()) + u" - "_s + orUnknown(t.album())};
        case View::Year:
            return {orUnknown(t.year() > 0 ? QString::number(t.year()) : QString{}),
                    orUnknown(t.effectiveAlbumArtist()) + u" - "_s + orUnknown(t.album())};
        case View::Label: {
            const QStringList labels = t.metaValues(u"LABEL"_s);
            return {orUnknown(labels.isEmpty() ? QString{} : labels.front()), orUnknown(t.effectiveAlbumArtist()),
                    orUnknown(t.album())};
        }
        case View::Artist:
        default:
            return {orUnknown(t.artists().isEmpty() ? QString{} : t.artists().front()), orUnknown(t.album())};
    }
}

// [$ifgreater(%totaldiscs%,1,[%discnumber%.],)%tracknumber%. ][%track artist% - ]%title%
QString LibraryWidget::leafName(const Track& t) const
{
    QString name;
    if(t.discTotal().toInt() > 1 && !t.discNumber().isEmpty()) {
        name += t.discNumber() + u"."_s;
    }
    if(!t.trackNumber().isEmpty()) {
        name += t.trackNumber().rightJustified(2, u'0') + u". "_s;
    }
    const QString artist = t.artists().join(u", "_s);
    if(!t.albumArtists().isEmpty() && !artist.isEmpty() && artist != t.albumArtists().join(u", "_s)) {
        name += artist + u" - "_s;
    }
    return name + t.effectiveTitle();
}

void LibraryWidget::rebuild()
{
    // keep the expanded paths across rebuilds
    QSet<QString> expanded;
    std::function<void(Node*, const QString&)> collect = [&](Node* n, const QString& path) {
        if(n->expanded) {
            expanded.insert(path);
        }
        for(auto& c : n->children) {
            collect(c.get(), path + u"\x1f"_s + c->name);
        }
    };
    if(m_root) {
        collect(m_root.get(), {});
    }

    const QString filter = m_search->text().trimmed();
    m_root               = std::make_unique<Node>();
    m_root->name         = tr("All Music");
    m_root->expanded     = true;

    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::vector<int> order(m_tracks.size());
    for(int i{0}; i < static_cast<int>(m_tracks.size()); ++i) {
        order[i] = i;
    }
    std::ranges::stable_sort(order, [&](int a, int b) {
        const Track& ta = m_tracks[a];
        const Track& tb = m_tracks[b];
        const QStringList pa = pathFor(ta);
        const QStringList pb = pathFor(tb);
        for(qsizetype k{0}; k < std::min(pa.size(), pb.size()); ++k) {
            if(const int c = collator.compare(pa[k], pb[k]); c != 0) {
                return c < 0;
            }
        }
        if(ta.discNumber().toInt() != tb.discNumber().toInt()) {
            return ta.discNumber().toInt() < tb.discNumber().toInt();
        }
        return ta.trackNumber().toInt() < tb.trackNumber().toInt();
    });

    for(const int i : order) {
        const Track& t = m_tracks[i];
        if(!filter.isEmpty()) {
            const QString hay = t.artists().join(u" "_s) + u" "_s + t.albumArtists().join(u" "_s) + u" "_s + t.album()
                              + u" "_s + t.title() + u" "_s + t.genres().join(u" "_s);
            if(!hay.contains(filter, Qt::CaseInsensitive)) {
                continue;
            }
        }
        Node* node = m_root.get();
        node->tracks.push_back(i);
        for(const QString& part : pathFor(t)) {
            Node* child{nullptr};
            if(!node->children.empty() && node->children.back()->name == part) {
                child = node->children.back().get();
            }
            if(!child) {
                auto created    = std::make_unique<Node>();
                created->name   = part;
                created->level  = node->level + 1;
                created->parent = node;
                child           = created.get();
                node->children.push_back(std::move(created));
            }
            child->tracks.push_back(i);
            node = child;
        }
        auto leaf    = std::make_unique<Node>();
        leaf->name   = leafName(t);
        leaf->level  = node->level + 1;
        leaf->parent = node;
        leaf->leaf   = true;
        leaf->tracks = {i};
        node->children.push_back(std::move(leaf));
    }

    // restore expansion (searching expands the first level for convenience)
    std::function<void(Node*, const QString&)> restore = [&](Node* n, const QString& path) {
        if(expanded.contains(path) || (!filter.isEmpty() && n->level == 0)) {
            n->expanded = true;
        }
        for(auto& c : n->children) {
            restore(c.get(), path + u"\x1f"_s + c->name);
        }
    };
    restore(m_root.get(), {});
    m_root->expanded = true;
    m_selected       = nullptr;
    buildAlbums();
    flatten();
}

// Albums for the grid. Same grouping as the playlist: album artist + album when tagged,
// otherwise folder + album (so "feat." tracks don't split an album). Search applies.
void LibraryWidget::buildAlbums()
{
    m_albums.clear();
    m_selectedAlbum = -1;
    static const QRegularExpression feat{uR"(\s*[\(\[]?\s*\b(feat\.?|ft\.?|featuring)\s.*$)"_s,
                                         QRegularExpression::CaseInsensitiveOption};
    QHash<QString, int> index;
    std::function<void(Node*)> walk = [&](Node* n) {
        if(n->leaf) {
            const Track& t    = m_tracks[n->tracks.front()];
            const QString key = t.albumArtists().isEmpty() ? u"dir|"_s + t.directory() + u"|"_s + t.album()
                                                           : u"aa|"_s + t.albumArtists().join(u","_s) + u"|"_s + t.album();
            auto it = index.find(key);
            if(it == index.end()) {
                QString artist = t.albumArtists().isEmpty() ? t.artist() : t.albumArtists().join(u", "_s);
                artist.remove(feat);
                it = index.insert(key, static_cast<int>(m_albums.size()));
                m_albums.push_back({orUnknown(t.album()), orUnknown(artist.trimmed()), {}});
            }
            m_albums[*it].tracks.push_back(n->tracks.front());
            return;
        }
        for(auto& c : n->children) {
            walk(c.get());
        }
    };
    if(m_root) {
        walk(m_root.get());
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::ranges::stable_sort(m_albums, [&collator](const Album& a, const Album& b) {
        if(const int c = collator.compare(a.artist, b.artist); c != 0) {
            return c < 0;
        }
        return collator.compare(a.title, b.title) < 0;
    });
}

// lib-images.js metrics: blockWidth = row.h * 4 * 1.5 ('Regular'), columns fill the width, gap shared out
double LibraryWidget::cellWidth() const
{
    const double block  = rowHeight() * 4 * 1.5;
    const double panelW = width() - m_theme->scale(40);
    const int columns   = std::max(1, static_cast<int>(panelW / block));
    return std::floor(panelW / columns);
}

int LibraryWidget::gridColumns() const
{
    return std::max(1, static_cast<int>((width() - m_theme->scale(40)) / cellWidth()));
}

double LibraryWidget::cellHeight() const
{
    // cover + two label lines (album, artist)
    return cellWidth() + rowHeight() * 2.2;
}

double LibraryWidget::contentHeight() const
{
    if(!m_grid) {
        return static_cast<double>(m_rows.size()) * rowHeight();
    }
    const int rows = (static_cast<int>(m_albums.size()) + gridColumns() - 1) / gridColumns();
    return rows * cellHeight() + m_theme->scale(10);
}

int LibraryWidget::albumAt(const QPoint& pos) const
{
    if(pos.y() < searchHeight()) {
        return -1;
    }
    const double x0  = m_theme->scale(20);
    const int column = static_cast<int>(std::floor((pos.x() - x0) / cellWidth()));
    const int row    = static_cast<int>(std::floor((pos.y() - searchHeight() + m_scroll) / cellHeight()));
    if(column < 0 || column >= gridColumns() || row < 0) {
        return -1;
    }
    const int idx = row * gridColumns() + column;
    return idx < static_cast<int>(m_albums.size()) ? idx : -1;
}

QPixmap LibraryWidget::albumCover(int index)
{
    const Album& album = m_albums[index];
    const Track& t     = m_tracks[album.tracks.front()];
    const QString key  = t.albumHash() + t.directory();
    if(const auto it = m_covers.constFind(key); it != m_covers.cend()) {
        return *it;
    }
    if(!m_coverRequests.contains(key)) {
        m_coverRequests.insert(key);
        const int size = static_cast<int>(cellWidth() * devicePixelRatioF());
        m_coverProvider->trackCoverThumbnailAsync(t, QSize{size, size}).then(this, [this, key](const QPixmap& pix) {
            m_covers.insert(key, pix);
            update();
        });
    }
    return {};
}

void LibraryWidget::selectAlbum(int index)
{
    m_selectedAlbum = index;
    if(index >= 0) {
        TrackSelection selection;
        for(const int i : m_albums[index].tracks) {
            selection.tracks.push_back(m_tracks[i]);
        }
        m_selection->changeSelectedTracks(m_context, selection);
    }
    update();
}

void LibraryWidget::paintGrid(QPainter& p)
{
    const Palette& pal  = m_theme->palette();
    const bool compact  = m_theme->compactMode();
    const QColor accent = m_theme->compactAccent();
    const int sh        = searchHeight();
    const double cw     = cellWidth();
    const double ch     = cellHeight();
    const int columns   = gridColumns();
    const double pad    = std::round(cw * 0.06);
    const double im     = cw - pad * 2;
    const double x0     = m_theme->scale(20);
    const QFont grpFont = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, m_theme->hdQhd4k(12, 14, 14));
    const QFont lotFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14) - 1);
    const QFontMetricsF grpFm{grpFont};
    const QFontMetricsF lotFm{lotFont};

    p.save();
    p.setClipRect(QRect{0, sh, width(), height() - sh});
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const int firstRow = std::max(0, static_cast<int>(std::floor(m_scroll / ch)));
    for(int i{firstRow * columns}; i < static_cast<int>(m_albums.size()); ++i) {
        const int row   = i / columns;
        const int col   = i % columns;
        const double x  = x0 + col * cw;
        const double y  = sh + row * ch - m_scroll + m_theme->scale(6);
        if(y > height()) {
            break;
        }
        const Album& album = m_albums[i];
        const bool playing = std::ranges::any_of(album.tracks, [this](int t) { return m_tracks[t].id() == m_playingId; });
        const bool selected = i == m_selectedAlbum;
        const bool hovered  = i == m_hoverAlbum;
        const QRectF cell{x, y, cw, ch};

        // drawSelBg: now playing / selection background behind the cell
        if(playing) {
            p.fillRect(cell, compact ? Glass::rowAccent(accent) : pal.l(u"nowPlayingBg"_s, pal.p(u"row_nowplaying_bg"_s)));
        }
        if(selected) {
            p.fillRect(cell, compact ? Glass::rowAccent(accent) : pal.l(u"nowPlayingBg"_s, pal.p(u"row_nowplaying_bg"_s)));
            p.setPen(QPen{compact ? Glass::line() : pal.l(u"selectionFrame"_s, pal.p(u"row_selection_frame"_s)), 1});
            p.setBrush(Qt::NoBrush);
            p.drawRect(cell.adjusted(0.5, 0.5, -0.5, -0.5));
        }

        // cover (square, centred crop) with a soft drop shadow (dropGrad)
        const QRectF imgRect{x + pad, y + pad, im, im};
        const QPixmap cover = albumCover(i);
        QLinearGradient right{imgRect.right(), 0, imgRect.right() + 4, 0};
        right.setColorAt(0, QColor{0, 0, 0, 56});
        right.setColorAt(1, QColor{0, 0, 0, 0});
        p.fillRect(QRectF{imgRect.right(), imgRect.top() + 2, 4, imgRect.height()}, right);
        QLinearGradient bottom{0, imgRect.bottom(), 0, imgRect.bottom() + 4};
        bottom.setColorAt(0, QColor{0, 0, 0, 56});
        bottom.setColorAt(1, QColor{0, 0, 0, 0});
        p.fillRect(QRectF{imgRect.left() + 2, imgRect.bottom(), imgRect.width(), 4}, bottom);
        if(!cover.isNull()) {
            const QSizeF src  = cover.size();
            const double side = std::min(src.width(), src.height());
            p.drawPixmap(imgRect, cover, QRectF{(src.width() - side) / 2, (src.height() - side) / 2, side, side});
        }
        else {
            // no row stripes on the glass backdrop: just a dim placeholder
            p.fillRect(imgRect, compact ? Glass::hover() : pal.l(u"rowStripes"_s, pal.p(u"row_stripes_bg"_s)));
            p.setFont(m_theme->symbols(im * 0.3));
            p.setPen(compact ? Glass::mutedText() : pal.l(u"count"_s, pal.p(u"row_title_normal"_s)));
            p.drawText(imgRect, Qt::AlignCenter, QString{QChar{0xF001}}); // MusicNote stub
        }
        if(hovered && !selected) {
            p.setPen(QPen{compact ? Glass::line() : pal.l(u"hoverFrame"_s, pal.p(u"row_selection_frame"_s)), 1});
            p.setBrush(Qt::NoBrush);
            p.drawRect(imgRect.adjusted(-0.5, -0.5, 0.5, 0.5));
        }

        // labels (albumArtLabelType 1: bottom) - album (group) and artist (lot)
        const double ly = imgRect.bottom() + m_theme->scale(6);
        p.setFont(grpFont);
        p.setPen(compact ? (playing ? accent : Glass::text())
                         : playing ? pal.l(u"text_nowp"_s, pal.p(u"row_title_playing"_s))
                         : (hovered || selected) ? pal.l(u"text_h"_s, pal.p(u"row_title_selected"_s))
                                                 : pal.l(u"text"_s, pal.p(u"row_title_normal"_s)));
        p.drawText(QRectF{imgRect.left(), ly, im, grpFm.height()}, Qt::AlignHCenter | Qt::AlignTop,
                   grpFm.elidedText(album.title, Qt::ElideRight, im));
        p.setFont(lotFont);
        QColor lot = compact ? Glass::secondaryText() : pal.l(u"text"_s, pal.p(u"row_title_normal"_s));
        lot.setAlphaF(0.75F);
        p.setPen(lot);
        p.drawText(QRectF{imgRect.left(), ly + grpFm.height(), im, lotFm.height()}, Qt::AlignHCenter | Qt::AlignTop,
                   lotFm.elidedText(album.artist, Qt::ElideRight, im));
    }
    p.restore();
}

void LibraryWidget::flatten()
{
    m_rows.clear();
    if(m_root) {
        flattenNode(m_root.get());
    }
    const double maxScroll = std::max(0.0, contentHeight() - (height() - searchHeight()));
    m_scroll               = std::clamp(m_scroll, 0.0, maxScroll);
    m_scrollTarget         = m_scroll;
    update();
}

void LibraryWidget::flattenNode(Node* node)
{
    m_rows.push_back(node);
    if(node->expanded) {
        for(auto& c : node->children) {
            flattenNode(c.get());
        }
    }
}

TrackList LibraryWidget::tracksOf(const Node* node) const
{
    TrackList list;
    list.reserve(node->tracks.size());
    for(const int i : node->tracks) {
        list.push_back(m_tracks[i]);
    }
    return list;
}

bool LibraryWidget::containsPlaying(const Node* node) const
{
    if(m_playingId < 0 || node == m_root.get()) {
        return false;
    }
    return std::ranges::any_of(node->tracks, [this](int i) { return m_tracks[i].id() == m_playingId; });
}

int LibraryWidget::rowAt(const QPoint& pos) const
{
    if(pos.y() < searchHeight()) {
        return -1;
    }
    const int row = static_cast<int>(std::floor((pos.y() - searchHeight() + m_scroll) / rowHeight()));
    return row >= 0 && row < static_cast<int>(m_rows.size()) ? row : -1;
}

void LibraryWidget::setScroll(double value, bool animate)
{
    const double maxScroll = std::max(0.0, contentHeight() - (height() - searchHeight()));
    m_scrollTarget         = std::clamp(value, 0.0, maxScroll);
    m_scrollAnim->stop();
    if(animate) {
        m_scrollAnim->setStartValue(m_scroll);
        m_scrollAnim->setEndValue(m_scrollTarget);
        m_scrollAnim->start();
    }
    else {
        m_scroll = m_scrollTarget;
        update();
    }
}

// * 6б scrollbar: the thumb is painted as a 6 px strip 2 px from the right edge, but it is grabbed
// * and dragged on a much wider hit box (a 16 px band ending at the edge), because a 6 px line is not
// * something a pointer can reliably catch. Everything below works in the same units the drawing code
// * uses (in particular the same scrollThumbHeight / scrollThumbTop), so the thumb under the pointer
// * is exactly the thumb that is painted and the list cannot drift from the handle. * //
double LibraryWidget::scrollThumbHeight() const
{
    const double viewH    = height() - searchHeight();
    const double contentH = contentHeight();
    if(contentH <= viewH) {
        return 0;
    }
    // The same formula as the painter: proportional to the visible part, but never thinner than 20 px.
    return std::max(m_theme->scale(20), viewH * viewH / contentH);
}

double LibraryWidget::scrollThumbTop() const
{
    const double viewH    = height() - searchHeight();
    const double contentH = contentHeight();
    const double thumbH   = scrollThumbHeight();
    if(thumbH <= 0 || contentH <= viewH) {
        return searchHeight();
    }
    return searchHeight() + (viewH - thumbH) * std::clamp(m_scroll / (contentH - viewH), 0.0, 1.0);
}

QRectF LibraryWidget::scrollTrack() const
{
    // Wide enough to grab with the mouse, aligned with the painted thumb's right edge. A 6 px line is
    // below any sensible aiming threshold, so the grab band is at least 16 px and reaches the edge.
    const double hitW = std::max(m_theme->scale(16), m_theme->scale(6) + m_theme->scale(10));
    const double top  = searchHeight();
    return {width() - hitW, top, hitW, static_cast<double>(height()) - top};
}

bool LibraryWidget::inScrollbar(const QPoint& pos) const
{
    return scrollThumbHeight() > 0 && scrollTrack().contains(QPointF{pos});
}

// Map a thumb top (the painted position) back to a scroll offset. Used by the drag handlers, so the
// list follows the pointer one to one: moving the thumb to the bottom of the track scrolls to the end.
void LibraryWidget::scrollToThumbTop(double thumbTop)
{
    const double viewH    = height() - searchHeight();
    const double contentH = contentHeight();
    const double thumbH   = scrollThumbHeight();
    const double travel   = viewH - thumbH;
    if(travel <= 0) {
        return;
    }
    const double ratio = std::clamp((thumbTop - searchHeight()) / travel, 0.0, 1.0);
    setScroll(ratio * (contentH - viewH), false);
}

// A click or a drag anywhere in the strip moves the list: the thumb follows the pointer. When the
// pointer is on the thumb the grab offset is kept (from mousePressEvent), so the thumb does not jump
// under the pointer; elsewhere it is centred on the pointer.
void LibraryWidget::scrollFromPosition(const QPoint& pos)
{
    scrollToThumbTop(pos.y() - m_scrollbarGrab);
}

void LibraryWidget::toggle(Node* node)
{
    if(!node || node->leaf) {
        return;
    }
    node->expanded = !node->expanded;
    flatten();
}

void LibraryWidget::select(Node* node)
{
    m_selected = node;
    if(node) {
        TrackSelection selection;
        selection.tracks = tracksOf(node);
        m_selection->changeSelectedTracks(m_context, selection);
    }
    update();
}

// double click: play the group (Georgia sends to the library playlist and plays)
void LibraryWidget::play(Node* node)
{
    if(!node || node->tracks.empty()) {
        return;
    }
    m_selection->startPlayback(tracksOf(node), 0);
}

void LibraryWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p{this};
    p.setRenderHint(QPainter::TextAntialiasing);
    const Palette& pal  = m_theme->palette();
    const bool compact  = m_theme->compactMode();
    const QColor accent = m_theme->compactAccent();
    // Compact layout: the same blurred cover as Lyrics and the other panels, no solid Georgia fill.
    if(compact) {
        m_theme->backdrop()->paint(p, this);
    }
    else {
        p.fillRect(rect(), pal.l(u"bg"_s, pal.p(u"bg"_s)));
    }

    // search box underline (lib.ui.col.s_line)
    const int sh = searchHeight();
    p.fillRect(QRect{m_theme->scaleI(20), m_search->geometry().bottom() + 2, width() - m_theme->scaleI(40), 1},
               compact ? Glass::line() : pal.l(u"s_line"_s, pal.p(u"header_line_normal"_s)));

    if(m_tracks.empty()) {
        p.setFont(m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14)));
        p.setPen(compact ? Glass::secondaryText() : pal.l(u"text"_s, pal.p(u"row_title_normal"_s)));
        p.drawText(rect().adjusted(0, sh, 0, 0), Qt::AlignCenter, tr("Nothing found\n\nAdd a library in fooyin's settings"));
        return;
    }

    if(m_grid) {
        paintGrid(p);
        drawScrollbar(p);
        return;
    }

    const QFont font      = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14));
    const QFont countFont = m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(12, 14, 14) - 2);
    const QFont iconFont  = m_theme->font(u"Segoe UI Symbol"_s, {}, 7);
    const QFontMetricsF fm{font};
    const int rh          = rowHeight();
    const double margin   = m_theme->scale(20);
    const double indent   = std::round(19.0 * (m_theme->resolution() == GeorgiaTheme::Res::UHD ? 2 : 1));
    const double space    = std::max(4.0, std::round(fm.horizontalAdvance(u' ')));
    const double iconW    = space + std::round(QFontMetricsF{iconFont}.horizontalAdvance(PlusLarge) + space / 3);
    const double sideMark = m_theme->scale(8);

    p.save();
    p.setClipRect(QRect{0, sh, width(), height() - sh});
    const int first = static_cast<int>(std::floor(m_scroll / rh));
    for(int i{std::max(0, first)}; i < static_cast<int>(m_rows.size()); ++i) {
        const double y = sh + i * rh - m_scroll;
        if(y > height()) {
            break;
        }
        Node* node           = m_rows[i];
        const bool hovered   = i == m_hover;
        const bool selected  = node == m_selected;
        const bool playing   = containsPlaying(node);
        const QRectF rowRect{0, y, static_cast<double>(width()), static_cast<double>(rh)};

        // full line selection / now playing (lib-populate.js draw: nowPlayingBg + sideMarker, selectionFrame)
        if(playing) {
            p.fillRect(rowRect, compact ? Glass::rowAccent(accent) : pal.l(u"nowPlayingBg"_s, pal.p(u"row_nowplaying_bg"_s)));
            p.fillRect(QRectF{0, y, sideMark, static_cast<double>(rh)},
                       compact ? accent : pal.l(u"sideMarker"_s, pal.p(u"row_sideMarker"_s)));
        }
        if(selected) {
            p.setPen(QPen{compact ? Glass::line() : pal.l(u"selectionFrame"_s, pal.p(u"row_selection_frame"_s)), 1});
            p.setBrush(Qt::NoBrush);
            p.drawRect(rowRect.adjusted(0.5, 0.5, -1.5, -0.5));
            p.fillRect(QRectF{0, y, sideMark, static_cast<double>(rh)},
                       compact ? accent : pal.l(u"sideMarker"_s, pal.p(u"row_sideMarker"_s)));
        }
        else if(hovered) {
            if(compact) {
                p.fillRect(rowRect, Glass::hover());
            }
            p.setPen(QPen{compact ? Glass::line() : pal.l(u"hoverFrame"_s, pal.p(u"row_selection_frame"_s)), 1});
            p.setBrush(Qt::NoBrush);
            p.drawRect(rowRect.adjusted(0.5, 0.5, -1.5, -0.5));
        }

        const double level = node == m_root.get() ? 0 : node->level;
        double x           = std::round(margin + indent * level);

        // node: Georgia 'Clean +|-' (nodeStyle 5)
        if(!node->leaf) {
            const QColor iconColour = compact ? (playing ? accent : hovered || selected ? Glass::text() : Glass::secondaryText())
                                    : playing  ? pal.l(u"text_nowp"_s, pal.p(u"row_title_playing"_s))
                                    : hovered  ? pal.l(u"iconPlus_h"_s, pal.p(u"row_title_selected"_s))
                                    : selected ? pal.l(u"iconPlus_sel"_s, pal.p(u"row_title_selected"_s))
                                               : pal.l(u"iconPlus"_s, pal.p(u"row_title_normal"_s));
            p.setFont(iconFont);
            p.setPen(iconColour);
            p.drawText(QRectF{x, y - 1, iconW, static_cast<double>(rh)}, Qt::AlignLeft | Qt::AlignVCenter,
                       node->expanded ? MinusLarge : PlusLarge);
            if(hovered) { // bold on hover: drawn twice, offset
                p.drawText(QRectF{x + 0.6, y - 1, iconW, static_cast<double>(rh)}, Qt::AlignLeft | Qt::AlignVCenter,
                           node->expanded ? MinusLarge : PlusLarge);
            }
        }
        x += iconW;

        // counts aligned right (nodeCounts: tracks)
        double countW{0};
        if(!node->leaf) {
            const QString count = QString::number(node->tracks.size());
            p.setFont(countFont);
            countW = QFontMetricsF{countFont}.horizontalAdvance(count) + rh * 0.2;
            p.setPen(compact ? Glass::mutedText() : pal.l(u"count"_s, pal.p(u"row_title_normal"_s)));
            p.drawText(QRectF{width() - margin - countW, y, countW, static_cast<double>(rh)},
                       Qt::AlignRight | Qt::AlignVCenter, count);
        }

        const QColor textColour = compact ? (playing ? accent : hovered || selected ? Glass::text() : Glass::secondaryText())
                                : playing  ? pal.l(u"text_nowp"_s, pal.p(u"row_title_playing"_s))
                                : selected ? pal.l(u"textSel"_s, pal.p(u"row_title_selected"_s))
                                : hovered  ? pal.l(u"text_h"_s, pal.p(u"row_title_selected"_s))
                                           : pal.l(u"text"_s, pal.p(u"row_title_normal"_s));
        QString text = node->name;
        if(playing && node->leaf) {
            text = u"♫  "_s + text; // Unicode.BeamedEighthNotes
        }
        p.setFont(font);
        p.setPen(textColour);
        const double available = width() - x - margin - countW - space;
        p.drawText(QRectF{x, y, available, static_cast<double>(rh)}, Qt::AlignLeft | Qt::AlignVCenter,
                   fm.elidedText(text, Qt::ElideRight, available));
    }
    p.restore();

    drawScrollbar(p);
}

// The scrollbar is drawn from the same helpers the drag handlers use, so what a click grabs is
// exactly what is painted. It stays visible while the pointer is in the strip, while it is being
// dragged and while the list is still animating, instead of only while the whole panel is hovered
// (that was why it seemed to vanish just as the pointer reached it).
void LibraryWidget::drawScrollbar(QPainter& p)
{
    const double thumbH = scrollThumbHeight();
    if(thumbH <= 0) {
        return;
    }
    if(!(underMouse() || m_scrollbarHover || m_scrollbarDrag || m_scrollAnim->state() == QAbstractAnimation::Running)) {
        return;
    }
    const bool compact = m_theme->compactMode();
    const Palette& pal = m_theme->palette();
    // While it is grabbed it is drawn a little wider, so the pointer visibly "holds" it. The right edge
    // stays where the old 6 px strip ended (2 px from the panel edge), so nothing else moves.
    const double w = m_theme->scale(m_scrollbarDrag ? 8 : 6);
    const double x = width() - m_theme->scale(2) - w;
    const QRectF thumb{x, scrollThumbTop(), w, thumbH};
    p.setPen(Qt::NoPen);
    p.setBrush(compact ? Glass::scrollbar() : pal.l(u"sbarNormal"_s, pal.p(u"sbar_thumb_normal"_s)));
    p.drawRoundedRect(thumb, w / 2, w / 2);
}

void LibraryWidget::wheelEvent(QWheelEvent* event)
{
    const double from = m_scrollAnim->state() == QAbstractAnimation::Running ? m_scrollTarget : m_scroll;
    setScroll(from - event->angleDelta().y() / 120.0 * (m_grid ? cellHeight() * 0.75 : rowHeight() * 3.0), true);
    event->accept();
}

void LibraryWidget::mousePressEvent(QMouseEvent* event)
{
    // 6б: the scrollbar is grabbed first, whatever is underneath it. A press on the strip starts a
    // drag; a press above or below the thumb jumps the list there and keeps dragging from that point.
    // The focus is deliberately not taken here: dragging a scrollbar is not a focus change, so typing
    // keeps going into the search box while the list is scrolled.
    if(event->button() == Qt::LeftButton && inScrollbar(event->position().toPoint())) {
        m_scrollAnim->stop();
        const double thumbTop = scrollThumbTop();
        const double thumbH   = scrollThumbHeight();
        const double y        = event->position().y();
        // Grabbing the thumb keeps the pointer's offset inside it; pressing elsewhere centres the
        // thumb on the pointer, so the list does not jump by half a thumb.
        m_scrollbarGrab = (y >= thumbTop && y <= thumbTop + thumbH) ? y - thumbTop : thumbH / 2;
        m_scrollbarDrag = true;
        scrollFromPosition(event->position().toPoint());
        update();
        return;
    }
    setFocus(Qt::MouseFocusReason);
    if(m_grid) {
        if(const int a = albumAt(event->position().toPoint()); a >= 0) {
            selectAlbum(a);
            // a click on an album opens its page in the Library Explorer
            if(event->button() == Qt::LeftButton) {
                emit m_theme->explorerAlbumRequested(m_tracks[m_albums[a].tracks.front()]);
            }
        }
        return;
    }
    const int row = rowAt(event->position().toPoint());
    if(row < 0) {
        FyWidget::mousePressEvent(event);
        return;
    }
    Node* node = m_rows[row];
    if(event->button() == Qt::LeftButton) {
        // clicking the +/- node (or anywhere on a collapsed parent's node area) toggles
        const double level  = node == m_root.get() ? 0 : node->level;
        const double nodeX  = m_theme->scale(20) + 19.0 * (m_theme->resolution() == GeorgiaTheme::Res::UHD ? 2 : 1) * level;
        const bool onNode   = event->position().x() >= nodeX - 4 && event->position().x() <= nodeX + m_theme->scale(18);
        if(onNode && !node->leaf) {
            toggle(node);
            return;
        }
        select(node);
    }
    else if(event->button() == Qt::RightButton) {
        select(node);
    }
}

void LibraryWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    // A double click on the scrollbar is still a scrollbar gesture, not an album/track one.
    if(inScrollbar(event->position().toPoint())) {
        mousePressEvent(event);
        return;
    }
    if(m_grid) {
        if(const int a = albumAt(event->position().toPoint()); a >= 0 && event->button() == Qt::LeftButton) {
            TrackList tracks;
            for(const int i : m_albums[a].tracks) {
                tracks.push_back(m_tracks[i]);
            }
            m_selection->startPlayback(tracks, 0);
        }
        return;
    }
    const int row = rowAt(event->position().toPoint());
    if(row < 0 || event->button() != Qt::LeftButton) {
        return;
    }
    Node* node = m_rows[row];
    if(node->leaf) {
        play(node);
    }
    else {
        toggle(node); // Georgia: double click on a parent expands; play via the menu or Enter
    }
}

void LibraryWidget::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint pos = event->position().toPoint();
    if(m_scrollbarDrag) {
        scrollFromPosition(pos);
        return;
    }
    // The thumb follows the pointer and is highlighted before it is grabbed, so it has to be visible
    // as soon as the pointer is in its (wider) hit box, not only when it is over the whole panel.
    const bool overScrollbar = inScrollbar(pos);
    if(overScrollbar != m_scrollbarHover) {
        m_scrollbarHover = overScrollbar;
        update();
    }
    setCursor(overScrollbar ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if(m_grid) {
        if(const int a = albumAt(pos); a != m_hoverAlbum) {
            m_hoverAlbum = a;
            update();
        }
        FyWidget::mouseMoveEvent(event);
        return;
    }
    const int row = rowAt(pos);
    if(row != m_hover) {
        m_hover = row;
        update();
    }
    FyWidget::mouseMoveEvent(event);
}

void LibraryWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if(m_scrollbarDrag) {
        m_scrollbarDrag = false;
        m_scrollbarHover = inScrollbar(event->position().toPoint());
        update();
        return;
    }
    FyWidget::mouseReleaseEvent(event);
}

void LibraryWidget::leaveEvent(QEvent* event)
{
    m_hover          = -1;
    m_hoverAlbum     = -1;
    m_scrollbarHover = false;
    update();
    FyWidget::leaveEvent(event);
}

void LibraryWidget::keyPressEvent(QKeyEvent* event)
{
    // 6б: the panel has the focus while browsing, and a plain letter should start a search rather
    // than be dropped. Anything printable that is not a shortcut goes into the search box: it takes
    // the focus and the key is replayed into it, so the very first character is not lost. Shortcuts
    // (Ctrl/Alt/Meta) and the browsing keys (arrows, Enter; they carry no text) fall through to the
    // list below, as before. Once the box has the focus it gets the keys directly, so this path is
    // only taken while the panel itself is focused.
    const bool printable = !event->text().isEmpty() && event->text().at(0).isPrint()
                        && !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier));
    // Backspace edits a filter that is already in the box, even after the panel took the focus back
    // (a click on the list does that), so the search can always be corrected without hunting for it.
    const bool editing = (event->key() == Qt::Key_Backspace || event->key() == Qt::Key_Delete)
                      && !m_search->text().isEmpty();
    if(printable || editing) {
        m_search->setFocus(Qt::OtherFocusReason);
        QCoreApplication::sendEvent(m_search, event);
        return;
    }
    if(m_rows.empty()) {
        FyWidget::keyPressEvent(event);
        return;
    }
    int row = 0;
    if(m_selected) {
        const auto it = std::ranges::find(m_rows, m_selected);
        row           = it == m_rows.end() ? 0 : static_cast<int>(std::distance(m_rows.begin(), it));
    }
    switch(event->key()) {
        case Qt::Key_Up:
            row = std::max(0, row - 1);
            break;
        case Qt::Key_Down:
            row = std::min(static_cast<int>(m_rows.size()) - 1, row + 1);
            break;
        case Qt::Key_Right:
            if(m_selected && !m_selected->leaf && !m_selected->expanded) {
                toggle(m_selected);
            }
            return;
        case Qt::Key_Left:
            if(m_selected && !m_selected->leaf && m_selected->expanded) {
                toggle(m_selected);
            }
            else if(m_selected && m_selected->parent) {
                select(m_selected->parent);
            }
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            play(m_selected);
            return;
        default:
            FyWidget::keyPressEvent(event);
            return;
    }
    select(m_rows[row]);
    const double y = row * rowHeight();
    if(y < m_scroll) {
        setScroll(y, true);
    }
    else if(y + rowHeight() > m_scroll + height() - searchHeight()) {
        setScroll(y + rowHeight() - (height() - searchHeight()), true);
    }
}

void LibraryWidget::contextMenuEvent(QContextMenuEvent* event)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    if(m_grid) {
        if(const int a = albumAt(event->pos()); a >= 0) {
            selectAlbum(a);
            QObject::connect(menu->addAction(tr("Play")), &QAction::triggered, this, [this, a]() {
                TrackList tracks;
                for(const int i : m_albums[a].tracks) {
                    tracks.push_back(m_tracks[i]);
                }
                m_selection->startPlayback(tracks, 0);
            });
            const Track first = m_tracks[m_albums[a].tracks.front()];
            QObject::connect(menu->addAction(tr("Open in Library Explorer")), &QAction::triggered, this,
                             [this, first]() { emit m_theme->explorerAlbumRequested(first); });
            QObject::connect(menu->addAction(tr("Show artist in Library Explorer")), &QAction::triggered, this,
                             [this, a]() { emit m_theme->explorerArtistRequested(m_albums[a].artist); });
            menu->addSeparator();
            m_selection->addTrackPlaylistContextMenu(menu);
            m_selection->addTrackQueueContextMenu(menu);
            menu->addSeparator();
            m_selection->addTrackContextMenu(menu, m_context);
            menu->addSeparator();
        }
    }
    else if(const int row = rowAt(event->pos()); row >= 0) {
        Node* node = m_rows[row];
        QObject::connect(menu->addAction(tr("Play")), &QAction::triggered, this, [this, node]() { play(node); });
        if(!node->tracks.empty()) {
            const Track first = m_tracks[node->tracks.front()];
            QObject::connect(menu->addAction(tr("Open album in Library Explorer")), &QAction::triggered, this,
                             [this, first]() { emit m_theme->explorerAlbumRequested(first); });
            const QString artist = first.albumArtists().isEmpty() ? first.artist() : first.albumArtists().join(u", "_s);
            QObject::connect(menu->addAction(tr("Show artist in Library Explorer")), &QAction::triggered, this,
                             [this, artist]() { emit m_theme->explorerArtistRequested(artist); });
        }
        menu->addSeparator();
        m_selection->addTrackPlaylistContextMenu(menu);
        m_selection->addTrackQueueContextMenu(menu);
        menu->addSeparator();
        m_selection->addTrackContextMenu(menu, m_context);
        menu->addSeparator();
    }

    auto* modeGroup = new QActionGroup(menu);
    auto* gridMode  = menu->addAction(tr("Album art grid"));
    auto* treeMode  = menu->addAction(tr("Tree"));
    for(auto* action : {gridMode, treeMode}) {
        action->setCheckable(true);
        modeGroup->addAction(action);
    }
    (m_grid ? gridMode : treeMode)->setChecked(true);
    const auto setMode = [this](bool grid) {
        m_grid   = grid;
        m_scroll = 0;
        m_theme->settings()->fileSet(u"Georgia/LibraryGrid"_s, grid);
        flatten();
    };
    QObject::connect(gridMode, &QAction::triggered, this, [setMode]() { setMode(true); });
    QObject::connect(treeMode, &QAction::triggered, this, [setMode]() { setMode(false); });
    auto* fullLayout = menu->addAction(tr("Full panel"));
    fullLayout->setCheckable(true);
    fullLayout->setChecked(m_theme->libraryFullLayout());
    QObject::connect(fullLayout, &QAction::toggled, this, [this](bool full) { m_theme->setLibraryFullLayout(full); });
    menu->addSeparator();

    QMenu* viewMenu = menu->addMenu(tr("View by"));
    auto* group     = new QActionGroup(viewMenu);
    const QStringList names{tr("Artist"), tr("Album Artist"), tr("Album Artist | Album"), tr("Album"),
                            tr("Genre"),  tr("Year"),         tr("Label")};
    for(int v{0}; v < names.size(); ++v) {
        auto* action = viewMenu->addAction(names[v]);
        action->setCheckable(true);
        action->setChecked(static_cast<int>(m_view) == v);
        group->addAction(action);
        QObject::connect(action, &QAction::triggered, this, [this, v]() {
            m_view = static_cast<View>(v);
            m_root.reset(); // view change: start collapsed
            rebuild();
        });
    }
    QObject::connect(menu->addAction(tr("Collapse all")), &QAction::triggered, this, [this]() {
        std::function<void(Node*)> collapse = [&](Node* n) {
            n->expanded = false;
            for(auto& c : n->children) {
                collapse(c.get());
            }
        };
        if(m_root) {
            collapse(m_root.get());
            m_root->expanded = true;
            flatten();
        }
    });
    menu->popup(event->globalPos());
}
} // namespace Fooyin::Georgia
