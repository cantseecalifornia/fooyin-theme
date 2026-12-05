#pragma once

#include <core/track.h>

#include <QBasicTimer>
#include <QHash>
#include <QImage>
#include <QWidget>

#include <vector>

namespace Fooyin {
class SettingsManager;
} // namespace Fooyin

class QNetworkAccessManager;
class QNetworkReply;

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's lyrics (gr-lyrics.js, lyricsLayout 'normal'): drawn over the album art,
 * synced lines highlighted and scrolled with easing, unsynced lyrics auto-scrolled over the track.
 */
class LyricsWidget : public QWidget
{
    Q_OBJECT

public:
    LyricsWidget(GeorgiaTheme* theme, QWidget* parent = nullptr);

    void setDetailsBackground(bool details);
    void setFullLayout(bool full);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    struct Line
    {
        QString content;
        double timestamp{0};
        int sentenceGroup{0};
        int wrapGroup{0};
        bool multiLine{false};
        double yOffset{0};
        bool highlight{false};
    };

    void loadForTrack();
    void fetchOnline(bool withAlbum);
    void applyRaw(const QStringList& raw);
    [[nodiscard]] QString cachePath() const;
    [[nodiscard]] QStringList findRawLyrics() const;
    void parse(const QStringList& raw);
    void layoutLines();
    void updateBounds();
    void seek();
    void advanceHighlighted();
    void setHighlight();
    void updateTimer();
    [[nodiscard]] double playbackTime() const;
    [[nodiscard]] double timestampAt(int index) const;
    void computeScrollSpeed();
    [[nodiscard]] QFont lyricsFont() const;
    [[nodiscard]] QFont modernFont() const;
    void updateBlurredCover();
    void paintModern(QPainter& p);
    void paintClassic(QPainter& p);
    [[nodiscard]] QFont highlightFont() const;
    [[nodiscard]] const QImage& shadowFor(const QString& text, const QFont& font, const QColor& colour);

    GeorgiaTheme* m_theme;
    bool m_detailsBg{false};
    bool m_fullLayout{false};

    QString m_trackKey;
    QStringList m_raw;
    bool m_synced{false};
    bool m_none{true};
    double m_lyricsOffset{0};
    std::vector<Line> m_lines;

    // geometry (Lyrics.setLyricsPosition / updateLyricsBounds), relative to this widget
    double m_x{0};
    double m_y{0};
    double m_w{0};
    double m_h{0};
    double m_lineHeight{40};
    double m_sentenceSpacing{30};
    double m_locusOffset{0};
    double m_top{0};
    double m_bot{0};

    // scrolling state
    int m_locus{-1};
    double m_scroll{0};
    double m_scrollStart{0};
    double m_scrollElapsed{0};
    double m_scrollDuration{200};
    double m_durationScroll{250};
    double m_minDurationScroll{250};
    double m_factor{20};
    double m_transitionOffset{0};
    bool m_newHighlighted{false};
    double m_dragOffset{0};
    QBasicTimer m_timer;

    QHash<QString, QImage> m_shadowCache;
    bool m_modern{true};
    QPixmap m_blurred; // modern: blurred, darkened cover backdrop
    QNetworkAccessManager* m_network{nullptr};
    QNetworkReply* m_reply{nullptr};
    bool m_searching{false};
};
} // namespace Fooyin::Georgia
