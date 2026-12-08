#pragma once

#include <gui/fywidget.h>

#include <QBasicTimer>
#include <QVariantAnimation>

#include <vector>

namespace Fooyin {
class ActionManager;
class MusicLibrary;
class TrackSelectionController;
} // namespace Fooyin

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's top menu bar in its default compact form (Buttons._createTopMenuButtons):
 * "☰ Menu" on the left and the panel buttons centred.
 */
class TopMenuWidget : public FyWidget
{
    Q_OBJECT

public:
    TopMenuWidget(GeorgiaTheme* theme, ActionManager* actionManager, TrackSelectionController* selection,
                  MusicLibrary* library, QWidget* parent = nullptr);
    ~TopMenuWidget() override;

    //! fooyin.conf key for the "hide window title bar" preference
    static constexpr auto HideTitleBarKey = "Georgia/HideTitleBar";

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    struct Button
    {
        QString key;
        QString label;
        QRectF rect;
        int state{0};
        int hoverAlpha{0};
        int downAlpha{0};
    };

    void layoutButtons();
    //! compact layout: relabels the Biography slot as Playlist (and back)
    void updatePanelButtons();
    //! compact layout: Rating is left out of the top menu (not laid out, not clickable)
    [[nodiscard]] bool panelButtonHidden(const QString& key) const;
    [[nodiscard]] Qt::Edges edgesAt(const QPoint& globalPos) const;
    void triggerCaption(const QString& key);
    void setExpanded(bool expanded);
    void hideFooyinMenuBar(bool hide);
    void zeroLayoutMargin(bool zero);
    [[nodiscard]] int buttonAt(const QPointF& pos) const;
    void setButtonState(int index, int state);
    void openMenu(int index);
    void openRatingMenu(const QPoint& globalPos);
    [[nodiscard]] QFont menuFont() const;
    [[nodiscard]] QFont captionFont() const;

    GeorgiaTheme* m_theme;
    ActionManager* m_actionManager;
    TrackSelectionController* m_selection;
    MusicLibrary* m_library;
    std::vector<Button> m_buttons;
    int m_pressed{-1};
    bool m_hideTitleBar{true};
    bool m_framelessApplied{false};
    bool m_overrideCursor{false};
    bool m_expanded{false};          // grSet.showTopMenuCompact == false
    bool m_restoreMenuBar{false};    // we hid fooyin's own menu bar
    bool m_filterInstalled{false};
    QBasicTimer m_collapseTimer;
    QVariantAnimation* m_expandAnim{nullptr};
    double m_expandProgress{0}; // 0 = compact, 1 = expanded
    double m_menuStartX{0};
    double m_menuFullW{0};
    QVariant m_savedMargin; // fooyin's Interface/EditableLayoutMargin before Georgia zeroed it
    QBasicTimer m_alphaTimer;
};
} // namespace Fooyin::Georgia
