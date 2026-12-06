#include "lyricswidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"

#include <core/player/playercontroller.h>
#include <utils/settings/settingsmanager.h>

#include <QCryptographicHash>
#include <QColor>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QUrlQuery>
#include <QFile>
#include <QFileInfo>
#include <QPainter>
#include <QResizeEvent>
#include <QRegularExpression>
#include <QTextLayout>
#include <QTimerEvent>

using namespace Qt::StringLiterals;

namespace {
const QRegularExpression LeadingTimestamps{uR"(^\s*((?:\[\d+:\d+(?:[.:]\d+)?\])+))"_s};
const QRegularExpression Timestamp{uR"(\[(\d+):(\d+)(?:[.:](\d+))?\])"_s};
const QRegularExpression EnhancedTimestamp{uR"(<\d+:\d+(?:[.:]\d+)?>)"_s};
const QRegularExpression OffsetTag{uR"(^\s*\[offset:\s*([+-]?\d+)\s*\])"_s, QRegularExpression::CaseInsensitiveOption};
const QRegularExpression IllegalFilename{uR"([\\/:*?"<>|])"_s};

double toMs(const QRegularExpressionMatch& m)
{
    const double minutes = m.captured(1).toDouble();
    const double seconds = m.captured(2).toDouble();
    const QString frac   = m.captured(3);
    const double fraction = frac.isEmpty() ? 0.0 : QString{u"0."_s + frac}.toDouble();
    return std::max(0.0, (minutes * 60 + seconds + fraction) * 1000);
}

QString tidy(QString line)
{
    line.remove(Timestamp);
    line.remove(EnhancedTimestamp);
    return line.trimmed();
}

double easeOutQuad(double t)
{
    return 1 - (1 - t) * (1 - t);
}

QColor blend(const QColor& a, const QColor& b, double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return QColor::fromRgbF(static_cast<float>(a.redF() + (b.redF() - a.redF()) * t),
                            static_cast<float>(a.greenF() + (b.greenF() - a.greenF()) * t),
                            static_cast<float>(a.blueF() + (b.blueF() - a.blueF()) * t),
                            static_cast<float>(a.alphaF() + (b.alphaF() - a.alphaF()) * t));
}

QStringList splitLines(const QString& text)
{
    return text.split(QRegularExpression{u"\r\n|\r|\n"_s});
}
} // namespace

namespace Fooyin::Georgia {
LyricsWidget::LyricsWidget(GeorgiaTheme* theme, QWidget* parent)
    : QWidget{parent}
    , m_theme{theme}
{
    setAttribute(Qt::WA_OpaquePaintEvent);

    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, [this]() {
        loadForTrack();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, [this]() {
        m_shadowCache.clear();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::coverChanged, this, &LyricsWidget::updateBlurredCover);
    // the backdrop crossfades on a track change: repaint with it, like the other panels do
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::panelChanged, this, [this]() {
        if(m_modern != m_theme->lyricsModern()) {
            QResizeEvent ev{size(), size()};
            resizeEvent(&ev);
            update();
        }
    });
    QObject::connect(m_theme, &GeorgiaTheme::panelChanged, this, [this]() {
        if(m_raw.isEmpty() && !m_searching && m_theme->lyricsOnline()) {
            m_trackKey.clear(); // online search was just enabled: try again
            loadForTrack();
        }
    });
    QObject::connect(m_theme->player(), &PlayerController::positionMoved, this, [this]() {
        seek();
        update();
    });
    QObject::connect(m_theme->player(), &PlayerController::playStateChanged, this, &LyricsWidget::updateTimer);
}

void LyricsWidget::setFullLayout(bool full)
{
    if(m_fullLayout != full) {
        m_fullLayout = full;
        QResizeEvent ev{size(), size()};
        resizeEvent(&ev);
        update();
    }
}

void LyricsWidget::setDetailsBackground(bool details)
{
    m_detailsBg = details;
    update();
}

QFont LyricsWidget::lyricsFont() const
{
    // grFont.lyrics = Font(fontLyrics 'Segoe UI', lyricsFontSize, bold)
    return m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(20, 22, 22), true);
}

// modern style: one large weight; the current line is emphasised by opacity and a gentle scale
QFont LyricsWidget::modernFont() const
{
    return m_theme->helvetica(u"75 Bold"_s, m_theme->hdQhd4k(26, 30, 30) * (m_fullLayout ? 1.0 : 0.85));
}

QFont LyricsWidget::highlightFont() const
{
    // grFont.lyricsHighlight: 1.5x for the current synced line (lyricsLargerCurrentSync)
    return m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(20, 22, 22) * 1.5, true);
}

// Lyrics.findLyrics + initLyrics: local .lrc/.txt files first, then the lyrics tags
QStringList LyricsWidget::findRawLyrics() const
{
    const Track& t = m_theme->track();
    if(!t.isValid()) {
        return {};
    }

    const auto clean = [](QString name) { return name.replace(IllegalFilename, u"_"_s); };
    const QString albumArtist = t.effectiveAlbumArtist();
    QStringList names{QFileInfo{t.filepath()}.completeBaseName(), // fooyin's lyrics plugin default (%filename%.lrc)
                      clean(t.title()),
                      clean(albumArtist + u" - "_s + t.title()),
                      clean(albumArtist + u" -"_s + t.title()),
                      clean(t.trackNumber() + u" - "_s + t.title()),
                      clean(t.trackNumber() + u" - "_s + albumArtist + u" - "_s + t.title())};

    QStringList dirs{t.path()};
    const QString saveDir = m_theme->settings()->fileValue(u"Lyrics/SaveDir"_s).toString();
    if(!saveDir.isEmpty() && !saveDir.contains(u'%')) {
        dirs << saveDir;
    }

    for(const QString& dir : dirs) {
        for(const QString& name : names) {
            if(name.trimmed().isEmpty()) {
                continue;
            }
            for(const char* ext : {"lrc", "txt"}) {
                QFile file{QDir{dir}.filePath(name + u"."_s + QString::fromLatin1(ext))};
                if(file.open(QIODevice::ReadOnly)) {
                    return splitLines(QString::fromUtf8(file.readAll()));
                }
            }
        }
    }

    // grTF.lyrics: %synced lyrics%, %syncedlyrics%, %lyrics%, %lyric%, %unsyncedlyrics%, %unsynced lyrics%
    for(const QString& tag : {u"SYNCED LYRICS"_s, u"SYNCEDLYRICS"_s, u"LYRICS"_s, u"LYRIC"_s, u"UNSYNCEDLYRICS"_s,
                              u"UNSYNCED LYRICS"_s}) {
        const QStringList values = t.metaValues(tag);
        if(!values.isEmpty() && !values.join(QString{}).trimmed().isEmpty()) {
            return splitLines(values.join(u"\n"_s));
        }
    }
    return {};
}

void LyricsWidget::loadForTrack()
{
    const Track& t    = m_theme->track();
    const QString key = t.isValid() ? t.uniqueFilepath() : QString{};
    if(key == m_trackKey && (!m_raw.isEmpty() || m_searching)) {
        return;
    }
    m_trackKey = key;
    if(m_reply) {
        m_reply->abort();
    }
    m_searching = false;

    QStringList raw = findRawLyrics();
    if(raw.isEmpty() && t.isValid()) {
        // cached LRCLIB result (an empty cache file marks "not found")
        if(QFile cached{cachePath()}; cached.open(QIODevice::ReadOnly)) {
            raw = splitLines(QString::fromUtf8(cached.readAll()));
            if(raw.join(QString{}).trimmed().isEmpty()) {
                raw.clear();
            }
        }
        else if(m_theme->lyricsOnline()) {
            m_searching = true;
            applyRaw({});
            fetchOnline(true);
            return;
        }
    }
    applyRaw(raw);
}

void LyricsWidget::applyRaw(const QStringList& raw)
{
    m_raw = raw;
    parse(m_raw);
    layoutLines();
    seek();
    updateTimer();
    update();
}

QString LyricsWidget::cachePath() const
{
    const Track& t    = m_theme->track();
    const QString id  = t.effectiveAlbumArtist() + u"|"_s + t.artist() + u"|"_s + t.title() + u"|"_s + t.album();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + u"/fooyin/georgia/lyrics"_s;
    return dir + u"/"_s
         + QString::fromLatin1(QCryptographicHash::hash(id.toUtf8(), QCryptographicHash::Sha1).toHex()) + u".lrc"_s;
}

// LRCLIB (https://lrclib.net): GET /api/get with artist, title, album and duration
void LyricsWidget::fetchOnline(bool withAlbum)
{
    const Track& t = m_theme->track();
    if(!m_network) {
        m_network = new QNetworkAccessManager(this);
    }

    QUrlQuery query;
    const QString artist = t.artists().isEmpty() ? t.effectiveAlbumArtist() : t.artists().front();
    query.addQueryItem(u"artist_name"_s, artist);
    query.addQueryItem(u"track_name"_s, t.title());
    if(withAlbum && !t.album().isEmpty()) {
        query.addQueryItem(u"album_name"_s, t.album());
    }
    if(t.duration() > 0) {
        query.addQueryItem(u"duration"_s, QString::number(std::round(static_cast<double>(t.duration()) / 1000.0)));
    }
    QUrl url{u"https://lrclib.net/api/get"_s};
    url.setQuery(query);

    QNetworkRequest request{url};
    request.setHeader(QNetworkRequest::UserAgentHeader, u"fooyin-georgia/0.1"_s);
    request.setTransferTimeout(10000);

    const QString key = m_trackKey;
    m_reply           = m_network->get(request);
    QNetworkReply* reply = m_reply;
    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply, key, withAlbum]() {
        reply->deleteLater();
        if(m_reply == reply) {
            m_reply = nullptr;
        }
        if(key != m_trackKey || reply->error() == QNetworkReply::OperationCanceledError) {
            return;
        }
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if(status == 404 && withAlbum) {
            fetchOnline(false); // retry without the album (singles, compilations)
            return;
        }

        QString lyrics;
        bool definitive{status == 404};
        if(reply->error() == QNetworkReply::NoError) {
            const QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();
            lyrics                = obj.value("syncedLyrics"_L1).toString();
            if(lyrics.trimmed().isEmpty()) {
                lyrics = obj.value("plainLyrics"_L1).toString();
            }
            definitive = true;
        }
        if(definitive) {
            // cache hits and misses (empty file), so the service is asked once per track
            QDir{}.mkpath(QFileInfo{cachePath()}.path());
            if(QFile cache{cachePath()}; cache.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                cache.write(lyrics.toUtf8());
            }
        }
        m_searching = false;
        applyRaw(lyrics.trimmed().isEmpty() ? QStringList{} : splitLines(lyrics));
    });
}

// Lyrics.parseLyrics / parseSyncLyrics / parseUnsyncedLyrics
void LyricsWidget::parse(const QStringList& raw)
{
    m_lines.clear();
    m_lyricsOffset = 0;
    m_none         = raw.isEmpty() || raw.join(QString{}).trimmed().isEmpty();
    m_synced       = false;

    if(m_none) {
        if(m_theme->track().isValid()) {
            // Lyrics.stringSearching / stringNoLyrics
            m_lines.push_back({m_searching ? u"Searching for lyrics..."_s : u"No lyrics found"_s, 0, 0});
        }
        return;
    }

    m_synced = std::ranges::any_of(raw, [](const QString& line) { return LeadingTimestamps.match(line).hasMatch(); });

    if(m_synced) {
        int sentenceGroup{0};
        double prev{-1};
        for(const QString& line : raw) {
            if(const auto off = OffsetTag.match(line); off.hasMatch()) {
                m_lyricsOffset = off.captured(1).toDouble();
                continue;
            }
            const auto lead = LeadingTimestamps.match(line);
            if(!lead.hasMatch()) {
                continue;
            }
            const QString content = tidy(line);
            auto it               = Timestamp.globalMatch(lead.captured(1));
            bool first{true};
            while(it.hasNext()) {
                const double ts = toMs(it.next());
                if(first) {
                    if(prev >= 0 && ts != prev) {
                        ++sentenceGroup;
                    }
                    prev  = ts;
                    first = false;
                }
                m_lines.push_back({content, ts, sentenceGroup});
            }
        }
        std::ranges::stable_sort(m_lines, [](const Line& a, const Line& b) {
            return a.timestamp < b.timestamp || (a.timestamp == b.timestamp && a.sentenceGroup < b.sentenceGroup);
        });
    }
    else {
        for(int i{0}; i < raw.size(); ++i) {
            m_lines.push_back({tidy(raw[i]), 0, i});
        }
    }
}

// Lyrics.formatLyrics: wrap, multi-line timing, vertical offsets
void LyricsWidget::layoutLines()
{
    if(m_lines.empty() || m_w <= 10) {
        return;
    }
    std::vector<Line> source;
    source.swap(m_lines);
    for(auto& line : source) {
        line.yOffset = 0;
    }

    if(m_synced && !source.front().content.isEmpty() && source.front().timestamp > m_durationScroll) {
        source.insert(source.begin(), Line{QString{}, 0, -1});
    }

    // font.lyrics is the larger font when lyricsLargerCurrentSync; modern wraps with its own font (+8% scale headroom)
    const QFont wrapFont = m_modern ? modernFont() : highlightFont();
    for(size_t i{0}; i < source.size(); ++i) {
        QStringList wrapped;
        QTextLayout layout{source[i].content, wrapFont};
        layout.beginLayout();
        QTextLine tl;
        while((tl = layout.createLine()).isValid()) {
            tl.setLineWidth(m_modern ? (m_w - 10) / 1.08 : m_w - 10);
            wrapped << source[i].content.mid(tl.textStart(), tl.textLength()).trimmed();
        }
        layout.endLayout();
        if(wrapped.isEmpty()) {
            wrapped << QString{};
        }

        if(wrapped.size() > 1) {
            const double numLines = wrapped.size();
            double maxScrollTime  = m_durationScroll * 2;
            if(i + 1 < source.size()) {
                maxScrollTime
                    = std::min(maxScrollTime * numLines, (source[i + 1].timestamp - source[i].timestamp) / numLines);
            }
            for(int j{0}; j < wrapped.size(); ++j) {
                Line line      = source[i];
                line.content   = wrapped[j];
                line.timestamp = source[i].timestamp + maxScrollTime * j;
                line.multiLine = j > 0;
                line.wrapGroup = static_cast<int>(i);
                m_lines.push_back(line);
            }
        }
        else {
            Line line      = source[i];
            line.content   = wrapped.front();
            line.wrapGroup = static_cast<int>(i);
            m_lines.push_back(line);
        }
    }

    // unsynced: spread the lines over the track (lyricsAutoScrollUnsynced)
    if(!m_synced && !m_none) {
        const double length = static_cast<double>(m_theme->track().duration());
        const double ratio  = length / std::max<size_t>(1, source.size());
        int groupIndex{-1};
        for(auto& line : m_lines) {
            if(!line.multiLine) {
                ++groupIndex;
            }
            line.timestamp = ratio * groupIndex;
        }
    }

    double y{0};
    for(size_t i{0}; i < m_lines.size(); ++i) {
        if(i > 0 && m_lines[i].sentenceGroup != m_lines[i - 1].sentenceGroup) {
            y += m_sentenceSpacing * 0.5;
        }
        m_lines[i].yOffset = y;
        y += m_lineHeight;
    }
}

// setLyricsPosition (lyricsLayout 'normal'): the album art area with a SCALE(40) margin
void LyricsWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    const double margin       = m_theme->scale(40);
    const double defaultSize  = m_theme->hdQhd4k(20, 22, 22);
    const double scaleFactor  = m_theme->hdQhd4k(20, 22, 22) / defaultSize;
    if(m_fullLayout) {
        // lyricsLayout 'full': 75% of the width, centred
        m_w = width() * 0.75 - margin * 2;
        m_x = (width() - m_w) * 0.5;
    }
    else {
        m_w = width() - margin * 2;
        m_x = margin;
    }
    m_y = margin;
    m_h = height() - margin * 2;
    m_modern                  = m_theme->lyricsModern();
    m_lineHeight              = m_modern ? std::round(QFontMetricsF{modernFont()}.height() * 1.25)
                                         : m_theme->scale(40 * scaleFactor);
    m_sentenceSpacing         = m_modern ? m_lineHeight * 0.5 : m_theme->scale(30 * scaleFactor);
    if(m_modern) {
        m_x = m_fullLayout ? width() * 0.12 : margin;
        m_w = m_fullLayout ? width() * 0.76 : width() - margin * 2;
    }
    // lyricsScrollAdaptive: durationScroll = round(lyricsScrollRateMax (375) * 2 / 3)
    m_durationScroll    = std::round(375.0 * 2 / 3);
    m_factor            = m_durationScroll < 1500 ? 20 : 24;
    m_minDurationScroll = std::min(m_durationScroll, 250.0);
    m_scrollDuration    = m_durationScroll * 16 / m_factor;
    m_shadowCache.clear();
    updateBounds();
    parse(m_raw);
    layoutLines();
    seek();
    updateBlurredCover();
}

void LyricsWidget::updateBlurredCover()
{
    m_blurred = {};
    const QPixmap& cover = m_theme->cover();
    if(cover.isNull() || width() <= 0 || height() <= 0) {
        return;
    }
    // downscale hard and upscale smooth: a cheap, very soft blur
    QImage small = cover.toImage().scaled(24, 24, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QImage tiny  = small.scaled(12, 12, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                      .scaled(48, 48, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const double dpr = devicePixelRatioF();
    QPixmap out{size() * dpr};
    out.setDevicePixelRatio(dpr);
    {
        QPainter p{&out};
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QSize target = QSize{width(), height()};
        const QSize fill   = tiny.size().scaled(target, Qt::KeepAspectRatioByExpanding);
        p.drawImage(QRect{QPoint{(width() - fill.width()) / 2, (height() - fill.height()) / 2}, fill}, tiny);
        p.fillRect(rect(), QColor{0, 0, 0, 115}); // darken for white text
    }
    m_blurred = out;
    update();
}

void LyricsWidget::updateBounds()
{
    if(m_lineHeight <= 0) {
        return;
    }
    const int linesDrawn = static_cast<int>(std::floor(m_h / m_lineHeight));
    const bool odd       = linesDrawn % 2;
    m_locusOffset        = m_h / 2 - (odd ? m_lineHeight / 2 : m_lineHeight);
    m_top = m_locusOffset - m_lineHeight * (std::floor(linesDrawn / 2.0) - (odd ? 1 : 2)) + m_y - m_lineHeight;
    m_bot = m_top + m_lineHeight * (linesDrawn - 2);
}

double LyricsWidget::playbackTime() const
{
    return static_cast<double>(m_theme->player()->currentPosition()) + m_lyricsOffset + m_transitionOffset;
}

double LyricsWidget::timestampAt(int index) const
{
    if(index < 0 || index >= static_cast<int>(m_lines.size())) {
        return 0;
    }
    return m_lines[index].timestamp;
}

void LyricsWidget::seek()
{
    for(auto& line : m_lines) {
        line.highlight = false;
    }
    m_scroll         = 0;
    m_newHighlighted = false;
    if(m_lines.empty()) {
        m_locus = -1;
        return;
    }
    const double now = playbackTime();
    int current{-1};
    int low{0};
    int high = static_cast<int>(m_lines.size()) - 1;
    while(low <= high) {
        const int mid = (low + high) / 2;
        if(m_lines[mid].timestamp <= now) {
            current = mid;
            low     = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }
    if(current >= 0) {
        const int group = m_lines[current].sentenceGroup;
        while(current > 0 && m_lines[current - 1].sentenceGroup == group) {
            --current;
        }
        m_locus = current;
        setHighlight();
    }
    else {
        m_locus = 0;
    }
}

void LyricsWidget::setHighlight()
{
    if(!m_synced || m_locus < 0) {
        return;
    }
    // lyricsTranslationHighlightMode 1: the first wrap group of the current sentence
    const int target = m_lines[m_locus].wrapGroup;
    for(auto& line : m_lines) {
        line.highlight = line.wrapGroup == target;
    }
}

// Lyrics.getScrollSpeed (adaptive)
void LyricsWidget::computeScrollSpeed()
{
    double duration = m_durationScroll;
    const double t1 = timestampAt(m_locus - 1);
    const double t2 = timestampAt(m_locus);
    const double t3 = timestampAt(m_locus + 1);
    if(t1 > 0 && t2 > 0 && t2 - t1 > 0) {
        const double backward = t2 - t1;
        const double forward  = (t3 > 0 && t3 - t2 > 0) ? t3 - t2 : backward;
        duration              = std::clamp(std::min(backward, forward), m_minDurationScroll, m_durationScroll);
    }
    constexpr double VariSpeed = 10 * 500;
    double diff1{0};
    double diff2{0};
    if(t1 > 0 && t2 > 0) {
        diff1 = t2 - t1;
        diff1 = diff1 > m_durationScroll ? diff1 * m_durationScroll / VariSpeed : 0;
    }
    if(t2 > 0 && t3 > 0) {
        diff2 = t3 - t2;
        diff2 = diff2 > m_durationScroll ? diff2 * m_durationScroll / VariSpeed : 0;
    }
    duration += std::min(std::min(diff1, diff2), m_durationScroll * 2);

    m_scrollDuration   = duration * 16 / m_factor;
    m_transitionOffset = duration / 2;
}

// Lyrics.advanceHighLighted
void LyricsWidget::advanceHighlighted()
{
    m_newHighlighted = true;
    m_scroll         = 0;
    if(m_locus >= 0) {
        for(auto& line : m_lines) {
            line.highlight = false;
        }
        const int group = m_lines[m_locus].sentenceGroup;
        int end         = m_locus;
        while(end < static_cast<int>(m_lines.size()) - 1 && m_lines[end + 1].sentenceGroup == group) {
            ++end;
        }
        const int next = end + 1;
        if(next < static_cast<int>(m_lines.size())) {
            m_scroll = m_lines[next].yOffset - m_lines[m_locus].yOffset;
            m_locus  = next;
        }
    }
    m_scrollStart   = m_scroll;
    m_scrollElapsed = 0;
    computeScrollSpeed();
    setHighlight();
}

void LyricsWidget::updateTimer()
{
    const bool run = isVisible() && m_theme->player()->playState() == Player::PlayState::Playing && !m_lines.empty();
    if(run && !m_timer.isActive()) {
        m_timer.start(16, Qt::PreciseTimer, this);
    }
    else if(!run && m_timer.isActive()) {
        m_timer.stop();
    }
}

void LyricsWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    loadForTrack();
    seek();
    updateTimer();
}

void LyricsWidget::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    updateTimer();
}

// Lyrics.smoothScroll / checkScroll, every 16ms
void LyricsWidget::timerEvent(QTimerEvent* event)
{
    if(event->timerId() != m_timer.timerId()) {
        QWidget::timerEvent(event);
        return;
    }
    if(m_locus < 0 || m_lines.empty()) {
        return;
    }

    bool needsAdvance{false};
    if(m_locus < static_cast<int>(m_lines.size()) - 1) {
        int next        = m_locus + 1;
        const int group = m_lines[m_locus].sentenceGroup;
        while(next < static_cast<int>(m_lines.size()) && m_lines[next].sentenceGroup == group) {
            ++next;
        }
        needsAdvance = next < static_cast<int>(m_lines.size()) && playbackTime() >= m_lines[next].timestamp;
    }

    if(needsAdvance) {
        advanceHighlighted();
        update();
    }
    else if(m_synced && !m_lines[m_locus].highlight && m_lines[m_locus].timestamp <= playbackTime()) {
        setHighlight(); // the first line, before any advance has happened
        update();
    }
    else if(m_newHighlighted) {
        m_scrollElapsed += 16;
        const double t = std::min(m_scrollElapsed / m_scrollDuration, 1.0);
        m_scroll       = std::max(0.0, m_scrollStart * (1 - easeOutQuad(t)));
        if(m_scroll <= 0) {
            m_newHighlighted = false;
        }
        update();
    }
}

void LyricsWidget::wheelEvent(QWheelEvent* event)
{
    event->ignore();
}

// Lyrics.getShadowBitmap: blurred text used as a soft drop shadow
const QImage& LyricsWidget::shadowFor(const QString& text, const QFont& font, const QColor& colour)
{
    const QString key = text + u"|"_s + QString::number(font.pixelSize()) + u"|"_s + colour.name(QColor::HexArgb) + u"|"_s
                      + QString::number(m_w) + u"|"_s + QString::number(m_lineHeight);
    if(const auto it = m_shadowCache.constFind(key); it != m_shadowCache.cend()) {
        return *it;
    }
    const double dpr = devicePixelRatioF();
    const int pad    = 4;
    const QRectF box{0, 0, m_w + 1 + pad * 2.0, m_lineHeight * 1.2 + pad * 2.0};
    QImage img{(box.size() * dpr).toSize(), QImage::Format_ARGB32_Premultiplied};
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);
    {
        QPainter p{&img};
        p.setFont(font);
        p.setPen(colour);
        p.drawText(box.adjusted(pad, pad, -pad, -pad), Qt::AlignCenter, text);
    }
    // two box blur passes (radius ~2px) over all channels
    const int w = img.width();
    const int h = img.height();
    QImage tmp  = img;
    for(int pass{0}; pass < 2; ++pass) {
        for(int y{0}; y < h; ++y) {
            const auto* src = reinterpret_cast<const QRgb*>(img.constScanLine(y));
            auto* dst       = reinterpret_cast<QRgb*>(tmp.scanLine(y));
            for(int x{0}; x < w; ++x) {
                int r{0}, g{0}, b{0}, a{0}, n{0};
                for(int k{-2}; k <= 2; ++k) {
                    const QRgb px = src[std::clamp(x + k, 0, w - 1)];
                    r += qRed(px);
                    g += qGreen(px);
                    b += qBlue(px);
                    a += qAlpha(px);
                    ++n;
                }
                dst[x] = qRgba(r / n, g / n, b / n, a / n);
            }
        }
        for(int y{0}; y < h; ++y) {
            auto* dst = reinterpret_cast<QRgb*>(img.scanLine(y));
            for(int x{0}; x < w; ++x) {
                int r{0}, g{0}, b{0}, a{0}, n{0};
                for(int k{-2}; k <= 2; ++k) {
                    const QRgb px = reinterpret_cast<const QRgb*>(tmp.constScanLine(std::clamp(y + k, 0, h - 1)))[x];
                    r += qRed(px);
                    g += qGreen(px);
                    b += qBlue(px);
                    a += qAlpha(px);
                    ++n;
                }
                dst[x] = qRgba(r / n, g / n, b / n, a / n);
            }
        }
    }
    if(m_shadowCache.size() > 400) {
        m_shadowCache.clear();
    }
    return *m_shadowCache.insert(key, img);
}

void LyricsWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p{this};
    p.setRenderHint(QPainter::TextAntialiasing);
    if(m_modern) {
        paintModern(p);
    }
    else {
        paintClassic(p);
    }
}

// Modern: blurred cover backdrop, left-aligned bold lines, focus by opacity, eased scale on the current line
void LyricsWidget::paintModern(QPainter& p)
{
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    // In the compact layout the whole window shares one blurred backdrop: paint this widget's band of
    // it, so the lyrics panel matches the top menu and the lower bar instead of showing a seam.
    if(compact) {
        m_theme->backdrop()->paint(p, this);
    }
    else if(!m_blurred.isNull()) {
        p.drawPixmap(0, 0, m_blurred);
    }
    else {
        p.fillRect(rect(), m_detailsBg ? pal.g(u"detailsBg"_s) : pal.p(u"bg"_s));
    }
    if(m_lines.empty() || m_locus < 0) {
        return;
    }

    // text colour: white over the darkened cover, otherwise the panel's text colour
    const bool overBackdrop = !m_blurred.isNull() || compact;
    const QColor base = overBackdrop ? QColor{255, 255, 255} : pal.p(u"row_title_normal"_s);
    const QFont font  = modernFont();
    const double lh   = m_lineHeight;
    const double tf   = std::clamp((lh - m_scroll) / lh, 0.0, 1.0); // 0 -> 1 while the new line settles in

    // keep the current line at ~40% of the height
    const double anchor   = height() * 0.4 - lh / 2;
    const double scrollTop = m_lines[m_locus].yOffset - anchor;
    const int currentGroup = m_lines[m_locus].sentenceGroup;

    p.setFont(font);
    for(const Line& line : m_lines) {
        const double y = std::round(line.yOffset - scrollTop + m_scroll);
        if(y > height() + lh) {
            break;
        }
        if(y < -lh * 2 || line.content.isEmpty()) {
            continue;
        }
        const bool current = m_synced ? line.highlight : line.sentenceGroup == currentGroup;
        const int distance = std::abs(line.sentenceGroup - currentGroup);

        double alpha = current ? 0.35 + 0.65 * tf : std::max(0.18, 0.45 - 0.07 * (distance - 1));
        if(!m_synced && !current) {
            alpha = std::max(0.25, 0.6 - 0.08 * distance);
        }
        // soft fade at the top and bottom edges
        const double edge = lh * 1.5;
        if(y < edge) {
            alpha *= std::clamp((y + lh) / (edge + lh), 0.0, 1.0);
        }
        if(y > height() - edge - lh) {
            alpha *= std::clamp((height() - y) / (edge + lh), 0.0, 1.0);
        }
        if(alpha <= 0.01) {
            continue;
        }

        QColor colour = base;
        colour.setAlphaF(static_cast<float>(alpha));
        const double scale = current && m_synced ? 1.0 + 0.08 * tf : 1.0;
        p.save();
        p.translate(m_x, y + lh / 2);
        p.scale(scale, scale);
        p.setPen(colour);
        p.drawText(QRectF{0, -lh / 2, m_w / scale, lh}, Qt::AlignLeft | Qt::AlignVCenter, line.content);
        p.restore();
    }
}

// MainUI.drawLyrics ('normal' layout) + Lyrics.drawLyrics / drawLyric
void LyricsWidget::paintClassic(QPainter& p)
{
    const Palette& pal = m_theme->palette();
    p.fillRect(rect(), m_detailsBg ? pal.g(u"detailsBg"_s) : pal.p(u"bg"_s));
    // (bgColour below mirrors this fill)

    if(m_lines.empty() || m_locus < 0) {
        return;
    }

    const double scrollTop = m_lines[m_locus].yOffset - m_locusOffset + m_dragOffset;
    const double y         = m_y + m_scroll;
    const double tf        = std::clamp((m_lineHeight - m_scroll) / m_lineHeight, 0.0, 1.0);
    const double tfIn      = m_lines[m_locus].multiLine ? 1.0 : tf;

    const QColor bgColour  = m_detailsBg ? pal.g(u"detailsBg"_s) : pal.p(u"bg"_s);
    QColor normal          = m_detailsBg ? pal.g(u"detailsText"_s) : pal.g(u"lyricsNormal"_s, pal.p(u"row_title_normal"_s));
    // without album art the base theme's lyrics colour can match the background: use the playlist text colour
    const auto lum = [](const QColor& c) { return 0.2126 * c.redF() + 0.7152 * c.greenF() + 0.0722 * c.blueF(); };
    if(std::abs(lum(normal) - lum(bgColour)) < 0.3) {
        normal = pal.p(u"row_title_normal"_s);
    }
    QColor highlightTarget = pal.g(u"lyricsHighlight"_s, normal);
    if(std::abs(lum(highlightTarget) - lum(bgColour)) < 0.3) {
        // pick the theme colour that stands out most from the background
        double best{-1};
        for(const QColor& c : {pal.p(u"header_artist_playing"_s), pal.p(u"row_sideMarker"_s), pal.p(u"row_title_playing"_s),
                               pal.g(u"progressBarFill"_s), normal}) {
            const double d = std::abs(lum(c) - lum(bgColour));
            if(d > best) {
                best            = d;
                highlightTarget = c;
            }
        }
    }
    const QColor highlight = m_synced ? blend(normal, highlightTarget, tfIn) : normal;
    QColor shadow = pal.g(u"lyricsShadow"_s, QColor{0, 0, 0, 120});
    if(lum(bgColour) > 0.6) {
        shadow.setAlpha(std::min(shadow.alpha(), 40)); // a dark halo looks dirty on light backgrounds
    }
    const QFont base       = lyricsFont();
    const QFont large      = highlightFont();

    for(const Line& line : m_lines) {
        const double lineY = std::round(y - scrollTop + line.yOffset);
        if(lineY > m_bot + m_lineHeight) {
            break;
        }
        if(lineY < m_top - m_lineHeight * 0.5) {
            continue;
        }
        const QFont& font   = (!m_synced || !line.highlight) ? base : large;
        const bool aboveTop = lineY < m_top;
        const bool visible  = !aboveTop && lineY <= m_bot;

        QColor colour;
        double alpha{1.0};
        if(!visible) {
            // lyricsFadeScroll: fade lines that scroll beyond the visible bounds
            const double raw = aboveTop ? (m_top - lineY) / m_lineHeight : (lineY - m_bot) / m_lineHeight;
            alpha            = 1 - std::clamp(raw, 0.0, 1.0);
            colour           = normal;
            colour.setAlphaF(static_cast<float>(colour.alphaF() * alpha));
        }
        else {
            colour = line.highlight ? highlight : normal;
        }
        if(line.content.isEmpty() || alpha <= 0) {
            continue;
        }

        const QRectF box{m_x, lineY - m_lineHeight * 0.1, m_w + 1, m_lineHeight * 1.2};

        // drop shadow (lyricsDropShadowLevel 'normal'): 1px offset
        const QImage& sh = shadowFor(line.content, font, shadow);
        p.setOpacity(alpha);
        p.drawImage(QPointF{box.x() + 1 - 4, box.y() + 1 - 4}, sh);
        p.setOpacity(1.0);

        p.setFont(font);
        p.setPen(colour);
        p.drawText(box, Qt::AlignCenter, line.content);
    }
}
} // namespace Fooyin::Georgia
