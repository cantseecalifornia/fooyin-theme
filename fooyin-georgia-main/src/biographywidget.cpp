#include "biographywidget.h"

#include "backdropwidget.h"
#include "georgiatheme.h"
#include "glassstyle.h"

#include <core/track.h>
#include <utils/settings/settingsmanager.h>

#include <QCryptographicHash>
#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QPalette>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QAbstractTextDocumentLayout>
#include <QTextDocument>
#include <QUrlQuery>
#include <QWheelEvent>

using namespace Qt::StringLiterals;

namespace {
QNetworkRequest makeRequest(const QUrl& url)
{
    QNetworkRequest request{url};
    request.setHeader(QNetworkRequest::UserAgentHeader, u"fooyin-georgia/0.1"_s);
    request.setTransferTimeout(10000);
    return request;
}
} // namespace

namespace Fooyin::Georgia {
BiographyWidget::BiographyWidget(GeorgiaTheme* theme, QWidget* parent)
    : FyWidget{parent}
    , m_theme{theme}
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_scrollAnim = new QVariantAnimation(this);
    m_scrollAnim->setDuration(300);
    m_scrollAnim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(m_scrollAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_scroll = v.toDouble();
        update();
    });
    QObject::connect(m_theme, &GeorgiaTheme::trackChanged, this, [this]() {
        if(isVisible()) {
            load();
        }
    });
    QObject::connect(m_theme, &GeorgiaTheme::paletteChanged, this, qOverload<>(&QWidget::update));
    QObject::connect(m_theme, &GeorgiaTheme::compactModeChanged, this, qOverload<>(&QWidget::update));
    // the backdrop crossfades on a track change: repaint with it, like the other panels do
    QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));
}

QString BiographyWidget::name() const
{
    return u"Georgia Biography"_s;
}

QString BiographyWidget::layoutName() const
{
    return u"GeorgiaBiography"_s;
}

QString BiographyWidget::currentArtist() const
{
    const Track& t = m_theme->track();
    QString artist = !t.albumArtists().isEmpty() ? t.albumArtists().front()
                   : t.artists().isEmpty()      ? QString{}
                                                : t.artists().front();
    // "A feat. B", "A ft. B", "A & B", "A, B", "A x B": the first artist
    static const QRegularExpression split{uR"(\s+(?:feat\.?|ft\.?|featuring|&|x|vs\.?|with)\s+|\s*[,;/]\s*)"_s,
                                          QRegularExpression::CaseInsensitiveOption};
    const QStringList parts = artist.split(split, Qt::SkipEmptyParts);
    return parts.isEmpty() ? artist.trimmed() : parts.front().trimmed();
}

QString BiographyWidget::cacheDir() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + u"/fooyin/georgia/biography"_s;
}

QString BiographyWidget::cacheKey(const QString& artist) const
{
    return QString::fromLatin1(QCryptographicHash::hash(artist.toLower().toUtf8(), QCryptographicHash::Sha1).toHex());
}

void BiographyWidget::showEvent(QShowEvent* event)
{
    FyWidget::showEvent(event);
    load();
}

void BiographyWidget::load()
{
    const QString artist = currentArtist();
    if(artist == m_artist && (!m_text.isEmpty() || !m_status.isEmpty())) {
        return;
    }
    m_artist = artist;
    m_title.clear();
    m_text.clear();
    m_image  = {};
    m_scroll = 0;
    m_status.clear();
    if(artist.isEmpty()) {
        update();
        return;
    }
    const QString cacheFile = cacheDir() + u"/"_s + cacheKey(artist) + u".json"_s;
    if(QFile file{cacheFile}; file.open(QIODevice::ReadOnly)) {
        const QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
        const qint64 missed   = obj.value("notFound"_L1).toInteger(-1);
        const bool legacyMiss = obj.isEmpty(); // misses cached by older versions
        const bool stale      = legacyMiss || (missed >= 0 && QDateTime::currentSecsSinceEpoch() - missed > 3 * 24 * 3600);
        if(!stale) {
            applyCached(artist);
            return;
        }
    }
    if(!m_theme->settings()->fileValue(u"Georgia/BiographyOnline"_s, true).toBool()) {
        m_status = tr("No biography found");
        update();
        return;
    }
    m_status = tr("Searching for biography...");
    update();
    search(artist);
}

void BiographyWidget::applyCached(const QString& artist)
{
    const QString base = cacheDir() + u"/"_s + cacheKey(artist);
    if(QFile file{base + u".json"_s}; file.open(QIODevice::ReadOnly)) {
        const QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
        m_title               = obj.value("title"_L1).toString();
        m_title.remove(QRegularExpression{uR"(\s*\([^)]*\)$)"_s}); // "Queen (band)" -> "Queen"
        m_text                = obj.value("extract"_L1).toString();
        m_text.replace(QRegularExpression{u" {2,}"_s}, u" "_s); // Wikipedia plain text leaves double spaces
    }
    m_image.load(base + u".img"_s);
    m_status = m_text.isEmpty() ? tr("No biography found") : QString{};
    update();
}

namespace {
const QStringList Languages{u"en"_s, u"tr"_s}; // English first, then Turkish Wikipedia

QStringList candidateTitles(const QString& artist, const QString& lang)
{
    if(lang == "tr"_L1) {
        return {artist + u" (müzik grubu)"_s, artist + u" (şarkıcı)"_s, artist + u" (rapçi)"_s,
                artist + u" (müzisyen)"_s, artist + u" (grup)"_s, artist};
    }
    return {artist + u" (band)"_s, artist + u" (musician)"_s, artist + u" (singer)"_s, artist + u" (rapper)"_s,
            artist + u" (group)"_s, artist};
}

bool isMusicDescription(const QString& description)
{
    static const QStringList words{
        u"band"_s,     u"musician"_s,   u"singer"_s,     u"rapper"_s,   u"group"_s,     u"composer"_s,
        u"songwriter"_s, u"dj"_s,       u"duo"_s,        u"music"_s,    u"producer"_s,  u"guitarist"_s,
        u"pianist"_s,  u"orchestra"_s,  u"vocalist"_s,   u"şarkıcı"_s,  u"müzisyen"_s,  u"rapçi"_s,
        u"grup"_s,     u"besteci"_s,    u"söz yazarı"_s, u"müzik"_s,    u"gitarist"_s,  u"yapımcı"_s};
    const QString d = description.toLower();
    return std::ranges::any_of(words, [&d](const QString& w) { return d.contains(w); });
}

QString apiBase(const QString& lang)
{
    return u"https://%1.wikipedia.org"_s.arg(lang);
}
} // namespace

// Wikipedia: the usual disambiguated titles for musicians, then a full-text search; English, then Turkish
void BiographyWidget::search(const QString& artist)
{
    if(!m_network) {
        m_network = new QNetworkAccessManager(this);
    }
    tryCandidates(artist, Languages.front(), candidateTitles(artist, Languages.front()));
}

void BiographyWidget::tryCandidates(const QString& artist, const QString& lang, QStringList candidates)
{
    if(candidates.isEmpty()) {
        searchFullText(artist, lang);
        return;
    }
    const QString title = candidates.takeFirst();
    const QUrl url{apiBase(lang) + u"/api/rest_v1/page/summary/"_s
                   + QString::fromLatin1(QUrl::toPercentEncoding(QString{title}.replace(u' ', u'_')))};
    QNetworkReply* reply = m_network->get(makeRequest(url));
    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply, artist, lang, title, candidates]() {
        reply->deleteLater();
        if(artist != m_artist) {
            return;
        }
        const QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();
        if(reply->error() == QNetworkReply::NoError && obj.value("type"_L1).toString() == "standard"_L1
           && isMusicDescription(obj.value("description"_L1).toString() + u" "_s
                                 + obj.value("extract"_L1).toString().left(300))) {
            fetchSummary(artist, lang, title);
            return;
        }
        tryCandidates(artist, lang, candidates);
    });
}

void BiographyWidget::searchFullText(const QString& artist, const QString& lang)
{
    QUrl url{apiBase(lang) + u"/w/api.php"_s};
    QUrlQuery query;
    query.addQueryItem(u"action"_s, u"query"_s);
    query.addQueryItem(u"list"_s, u"search"_s);
    query.addQueryItem(u"srsearch"_s, artist + (lang == "tr"_L1 ? u" şarkıcı"_s : u" band"_s));
    query.addQueryItem(u"srlimit"_s, u"5"_s);
    query.addQueryItem(u"format"_s, u"json"_s);
    url.setQuery(query);
    QNetworkReply* reply = m_network->get(makeRequest(url));
    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply, artist, lang]() {
        reply->deleteLater();
        if(artist != m_artist) {
            return;
        }
        const QJsonArray results
            = QJsonDocument::fromJson(reply->readAll()).object().value("query"_L1).toObject().value("search"_L1).toArray();
        for(const auto& r : results) {
            const QString title = r.toObject().value("title"_L1).toString();
            if(title.startsWith(artist, Qt::CaseInsensitive)) {
                fetchSummary(artist, lang, title);
                return;
            }
        }
        notFound(artist, lang);
    });
}

void BiographyWidget::notFound(const QString& artist, const QString& lang)
{
    // try the next language before giving up
    const qsizetype next = Languages.indexOf(lang) + 1;
    if(next > 0 && next < Languages.size()) {
        tryCandidates(artist, Languages.at(next), candidateTitles(artist, Languages.at(next)));
        return;
    }
    QDir{}.mkpath(cacheDir());
    if(QFile file{cacheDir() + u"/"_s + cacheKey(artist) + u".json"_s}; file.open(QIODevice::WriteOnly)) {
        QJsonObject miss;
        miss["artist"_L1]   = artist;
        miss["notFound"_L1] = QDateTime::currentSecsSinceEpoch(); // retried after a few days
        file.write(QJsonDocument{miss}.toJson());
    }
    m_status = tr("No biography found");
    update();
}

void BiographyWidget::fetchSummary(const QString& artist, const QString& lang, const QString& title)
{
    const QUrl url{apiBase(lang) + u"/api/rest_v1/page/summary/"_s
                   + QString::fromLatin1(QUrl::toPercentEncoding(QString{title}.replace(u' ', u'_')))};
    QNetworkReply* reply = m_network->get(makeRequest(url));
    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply, artist, lang]() {
        reply->deleteLater();
        if(artist != m_artist) {
            return;
        }
        const QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();
        QDir{}.mkpath(cacheDir());
        const QString base = cacheDir() + u"/"_s + cacheKey(artist);
        if(QFile file{base + u".json"_s}; file.open(QIODevice::WriteOnly)) {
            QJsonObject cached;
            cached["artist"_L1]  = artist;
            cached["lang"_L1]    = lang;
            cached["title"_L1]   = obj.value("title"_L1);
            cached["extract"_L1] = obj.value("extract"_L1);
            file.write(QJsonDocument{cached}.toJson());
            file.close();
        }
        QString image = obj.value("originalimage"_L1).toObject().value("source"_L1).toString();
        if(image.isEmpty()) {
            image = obj.value("thumbnail"_L1).toObject().value("source"_L1).toString();
        }
        applyCached(artist);
        if(!image.isEmpty()) {
            fetchImage(artist, image);
        }

        // the whole lead section reads more like Georgia's biographies than the one-paragraph summary
        QUrl url{apiBase(lang) + u"/w/api.php"_s};
        QUrlQuery query;
        query.addQueryItem(u"action"_s, u"query"_s);
        query.addQueryItem(u"prop"_s, u"extracts"_s);
        query.addQueryItem(u"exintro"_s, u"1"_s);
        query.addQueryItem(u"explaintext"_s, u"1"_s);
        query.addQueryItem(u"redirects"_s, u"1"_s);
        query.addQueryItem(u"format"_s, u"json"_s);
        query.addQueryItem(u"titles"_s, obj.value("title"_L1).toString());
        url.setQuery(query);
        QNetworkReply* intro = m_network->get(makeRequest(url));
        QObject::connect(intro, &QNetworkReply::finished, this, [this, intro, artist, base]() {
            intro->deleteLater();
            const QJsonObject pages = QJsonDocument::fromJson(intro->readAll())
                                          .object()
                                          .value("query"_L1)
                                          .toObject()
                                          .value("pages"_L1)
                                          .toObject();
            for(const auto& page : pages) {
                const QString text = page.toObject().value("extract"_L1).toString().trimmed();
                if(text.size() > 50) {
                    QFile file{base + u".json"_s};
                    if(file.open(QIODevice::ReadOnly)) {
                        QJsonObject cached = QJsonDocument::fromJson(file.readAll()).object();
                        file.close();
                        cached["extract"_L1] = text;
                        if(file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                            file.write(QJsonDocument{cached}.toJson());
                            file.close(); // flush before applyCached() reads it back
                        }
                    }
                    if(artist == m_artist) {
                        const QPixmap image = m_image;
                        applyCached(artist);
                        if(m_image.isNull()) {
                            m_image = image;
                        }
                    }
                }
                break;
            }
        });
    });
}

void BiographyWidget::fetchImage(const QString& artist, const QString& url)
{
    QNetworkReply* reply = m_network->get(makeRequest(QUrl{url}));
    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply, artist]() {
        reply->deleteLater();
        QImage img;
        if(!img.loadFromData(reply->readAll())) {
            return;
        }
        if(img.width() > 1200) {
            img = img.scaledToWidth(1200, Qt::SmoothTransformation);
        }
        img.save(cacheDir() + u"/"_s + cacheKey(artist) + u".img"_s, "JPG", 90);
        if(artist == m_artist) {
            m_image = QPixmap::fromImage(img);
            update();
        }
    });
}

void BiographyWidget::wheelEvent(QWheelEvent* event)
{
    const double maxScroll = std::max(0.0, m_contentHeight - height());
    const double from = m_scrollAnim->state() == QAbstractAnimation::Running ? m_scrollAnim->endValue().toDouble() : m_scroll;
    const double to   = std::clamp(from - event->angleDelta().y() / 120.0 * m_theme->scale(60), 0.0, maxScroll);
    m_scrollAnim->stop();
    m_scrollAnim->setStartValue(m_scroll);
    m_scrollAnim->setEndValue(to);
    m_scrollAnim->start();
    event->accept();
}

void BiographyWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p{this};
    p.setRenderHint(QPainter::TextAntialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const Palette& pal = m_theme->palette();
    const bool compact = m_theme->compactMode();
    // Compact layout: the shared blurred cover, light text, no solid Georgia fill.
    if(compact) {
        m_theme->backdrop()->paint(p, this);
    }
    else {
        p.fillRect(rect(), pal.p(u"bg"_s));
    }

    const double margin = m_theme->scale(40);
    const double w      = width() - margin * 2;
    double y            = margin - m_scroll;

    if(!m_status.isEmpty() && m_text.isEmpty()) {
        p.setFont(m_theme->font(u"Segoe UI"_s, u"Semibold"_s, m_theme->hdQhd4k(15, 17, 17)));
        p.setPen(compact ? Glass::secondaryText() : pal.p(u"row_title_normal"_s));
        p.drawText(rect(), Qt::AlignCenter, m_status);
        return;
    }

    // artist photo
    if(!m_image.isNull()) {
        const double maxH = height() * 0.5;
        QSizeF size       = QSizeF{m_image.size()}.scaled(QSizeF{w, maxH}, Qt::KeepAspectRatio);
        p.drawPixmap(QRectF{margin + (w - size.width()) / 2, y, size.width(), size.height()}, m_image,
                     QRectF{m_image.rect()});
        y += size.height() + m_theme->scale(20);
    }

    // artist name (playlist header font) and text
    const QFont titleFont = m_theme->font(u"Segoe UI"_s, u"Semibold"_s, m_theme->hdQhd4k(15, 17, 17) + 5);
    p.setFont(titleFont);
    p.setPen(compact ? Glass::text() : pal.p(u"header_artist_normal"_s));
    const double titleH = QFontMetricsF{titleFont}.height();
    p.drawText(QRectF{margin, y, w, titleH}, Qt::AlignLeft | Qt::AlignVCenter, m_title.isEmpty() ? m_artist : m_title);
    y += titleH + m_theme->scale(10);
    p.setPen(QPen{compact ? Glass::line() : pal.p(u"header_line_normal"_s), 1});
    p.drawLine(QPointF{margin, std::floor(y) + 0.5}, QPointF{margin + w, std::floor(y) + 0.5});
    y += m_theme->scale(14);

    QTextDocument doc;
    doc.setDefaultFont(m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(14, 16, 16)));
    doc.setTextWidth(w);
    doc.setPlainText(m_text);
    QTextOption option = doc.defaultTextOption();
    option.setWrapMode(QTextOption::WordWrap);
    doc.setDefaultTextOption(option);
    doc.setDefaultStyleSheet({});
    p.save();
    p.translate(margin, y);
    const QColor body = compact ? Glass::text() : pal.p(u"row_title_normal"_s);
    p.setPen(body);
    QAbstractTextDocumentLayout::PaintContext ctx;
    ctx.palette.setColor(QPalette::Text, body);
    doc.documentLayout()->draw(&p, ctx);
    p.restore();
    y += doc.size().height() + margin;

    if(!m_text.isEmpty()) {
        p.setFont(m_theme->font(u"Segoe UI"_s, {}, m_theme->hdQhd4k(11, 12, 12)));
        p.setPen(compact ? Glass::mutedText() : pal.p(u"header_info_normal"_s));
        p.drawText(QRectF{margin, y - margin + m_theme->scale(6), w, m_theme->scale(20)}, Qt::AlignRight,
                   u"Source: Wikipedia (CC BY-SA)"_s);
    }
    m_contentHeight = y + m_scroll;
}
} // namespace Fooyin::Georgia
