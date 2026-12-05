#pragma once

#include <gui/fywidget.h>

#include <QPixmap>
#include <QVariantAnimation>

class QNetworkAccessManager;

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's Biography panel: artist photo and biography text in the side panel.
 * Georgia read last.fm; this uses Wikipedia (no API key), cached on disk.
 */
class BiographyWidget : public FyWidget
{
    Q_OBJECT

public:
    explicit BiographyWidget(GeorgiaTheme* theme, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void load();
    void search(const QString& artist);
    void tryCandidates(const QString& artist, const QString& lang, QStringList candidates);
    void searchFullText(const QString& artist, const QString& lang);
    void notFound(const QString& artist, const QString& lang);
    void fetchSummary(const QString& artist, const QString& lang, const QString& title);
    void fetchImage(const QString& artist, const QString& url);
    void applyCached(const QString& artist);
    [[nodiscard]] QString cacheDir() const;
    [[nodiscard]] QString cacheKey(const QString& artist) const;
    [[nodiscard]] QString currentArtist() const;

    GeorgiaTheme* m_theme;
    QNetworkAccessManager* m_network{nullptr};
    QString m_artist;
    QString m_title;
    QString m_text;
    QString m_status;
    QPixmap m_image;
    double m_scroll{0};
    double m_contentHeight{0};
    QVariantAnimation* m_scrollAnim{nullptr};
};
} // namespace Fooyin::Georgia
