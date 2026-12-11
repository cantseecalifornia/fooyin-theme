#pragma once

#include <gui/fywidget.h>

#include <QBasicTimer>
#include <QRectF>
#include <QVariantAnimation>

#include <array>

namespace Fooyin::Georgia {
class GeorgiaTheme;

/*!
 * Georgia-ReBORN's lower bar (MainUI.drawLowerBar): artist/title, playback time, progress bar,
 * transport buttons and the auto-hiding volume bar.
 */
class LowerBarWidget : public FyWidget
{
    Q_OBJECT

public:
    explicit LowerBarWidget(GeorgiaTheme* theme, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

    void saveLayoutData(QJsonObject& layout) override;
    void loadLayoutData(const QJsonObject& layout) override;

    //! marker written into the layout JSON so an older saved copy can be detected and replaced
    static constexpr auto CompactLayoutKey = "CompactLayout";
    //! layout version of the compact lower bar (see GeorgiaPlugin::initialise); 2 = the 5г metrics
    static constexpr int CompactLayoutVersion = 2;
    //! total height of the compact bar (GeorgiaPlugin sizes the layout splitter from this)
    static constexpr double CompactHeight = 186;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    enum Btn : uint8_t
    {
        Stop = 0,
        Prev,
        PlayPause,
        Next,
        PlaybackOrder,
        Volume,
        Count
    };

    // * Compact layout metrics (see paintCompact) * //
    static constexpr double CompactMargin       = 22;  //!< side margin of the text and the seekbar
    static constexpr double CompactTitleTop     = 14;  //!< top of the title line
    static constexpr double CompactTitleH       = 28;  //!< title line box
    static constexpr double CompactArtistH      = 22;  //!< artist line box
    static constexpr double CompactMaxGap       = 20;  //!< title/artist block -> transport row
    static constexpr double CompactButtonH      = 64;  //!< play/pause circle diameter
    static constexpr double CompactGlyphSize    = 30;  //!< glyph size of the smaller transport buttons
    static constexpr double CompactHitSize      = 48;  //!< hit area of the smaller transport buttons
    static constexpr double CompactButtonStep   = 88;  //!< distance between the transport button centres
    static constexpr double CompactMinStep      = 64;  //!< the step is never squeezed below this
    static constexpr double CompactVolumeGap    = 28;  //!< volume group -> right edge
    static constexpr double CompactGlyphGap     = 14;  //!< volume glyph -> slider
    static constexpr double CompactVolumeW      = 130; //!< volume slider width in a normal window
    static constexpr double CompactMinVolumeW   = 80;  //!< first thing to give way on a narrow window
    static constexpr double CompactBottomGap    = 18;  //!< time row -> bottom edge
    static constexpr double CompactTimeH        = 24;  //!< time row box
    static constexpr double CompactSliderH      = 6;   //!< seekbar and volume bar thickness
    static constexpr double CompactSliderHoverH = 8;   //!< ... while the pointer is on it
    static constexpr double CompactKnobR        = 6;   //!< handle radius, always visible
    static constexpr double CompactKnobHoverR   = 9;   //!< ... while the pointer is on the bar
    static constexpr double CompactKnobDragR    = 10;  //!< ... while dragging
    static constexpr int CompactHoverMs         = 120; //!< slider handle growth / button colour fade
    //! Transport row of the compact layout: shuffle, previous, play/pause, next. The volume slider
    //! sits to the right of the row as its own group, so the row itself is four buttons wide.
    static constexpr std::array<Btn, 4> CompactButtons{Btn::PlaybackOrder, Btn::Prev, Btn::PlayPause, Btn::Next};
    struct Button
    {
        QRectF rect;
        int state{0}; // 0 default, 1 hovered, 2 down (Georgia ButtonState)
        int hoverAlpha{0};
        int downAlpha{0};
        // * 6е: compact layout colour fade * //
        //! how far the button has faded towards the hovered / pressed accent shade (0..1). The
        //! compact layout has no hover circle behind the glyph any more, so the colour of the glyph
        //! (and of the play/pause circle) is the whole feedback. The default layout does not use
        //! these: it keeps the alpha timer and its own alphas.
        double hoverProgress{0.0};
        double downProgress{0.0};
        //! the ButtonState the two fades are heading to (skips a restart on every pointer move)
        int fadeState{0};
        //! one animation per fade, so entering and leaving the button are both smooth
        QVariantAnimation* hoverAnim{nullptr};
        QVariantAnimation* downAnim{nullptr};
    };
    struct Metrics
    {
        double edgeMargin{40};
        double lowerBarHeight{120};
        double textMargin{15};
        double seekbarX{40};
        double seekbarY{80};
        double seekbarW{0};
        double seekbarH{12};
        double btnSize{32};
        double btnSpacing{5};
        double btnY{0};
        QRectF volumeBar;
        //! compact layout: the time row is a slider with a round handle, title and artist above it
        bool compact{false};
        double seekbarKnob{0};
        double titleY{0};
        //! 6в: the title and artist rows are links into the Library; these are their hit boxes
        QRectF titleRect;
        QRectF artistRect;
        //! compact layout: the transport row is centred on the window, the volume group on the right
        double btnStep{0};
        QRectF volumeGlyph;
        bool volumeGlyphShown{true};
    };

    void updateFixedHeight();
    void layoutButtons();
    [[nodiscard]] Metrics metrics() const;
    //! compact layout: title over artist, slider with a handle, centred transport row
    void paintCompact(QPainter& p, const Metrics& m);
    //! compact layout: the handle of a slider grows while the pointer is on it
    void startBarHover(QVariantAnimation* anim, double& progress, bool& state, bool on);
    //! 6е: the compact buttons fade to their hovered / pressed accent shade (paintCompact only)
    void startButtonFade(int index, int state);
    [[nodiscard]] double compactKnobRadius(const Metrics& m, double hover, bool dragging) const;
    [[nodiscard]] double compactSliderThickness(const Metrics& m, double hover) const;
    void drawButton(QPainter& p, int index, const QString& icon);
    void drawCompactButton(QPainter& p, int index, const QString& icon);
    void setButtonState(int index, int state);
    [[nodiscard]] int buttonAt(const QPointF& pos) const;
    [[nodiscard]] bool inSeekbar(const QPointF& pos) const;
    [[nodiscard]] bool inVolumeBar(const QPointF& pos) const;
    void seekTo(double x);
    void setVolumeFromX(double x);
    //! compact layout: the volume glyph is a real button again and mutes / unmutes the player
    void toggleMute();
    void triggerButton(int index);
    [[nodiscard]] QString timeText() const;
    [[nodiscard]] bool compact() const;

    // * 6в: the compact bar's title and artist are links into the Library * //
    enum Link : uint8_t
    {
        NoLink = 0,
        ArtistLink, //!< the artist row: the Library opens on this artist's albums
        TitleLink,  //!< the title row: the Library opens on the current track's album
    };
    //! which of the two text rows the pointer is on (only when there is an active track)
    [[nodiscard]] Link linkAt(const QPointF& pos) const;
    //! switch to the Library page and ask it to reveal the artist / the album of the current track
    void openLibraryLink(Link link);

    GeorgiaTheme* m_theme;
    std::array<Button, Btn::Count> m_buttons;
    int m_pressedButton{-1};
    //! 6в: the text row the press landed on; the link opens on release, over the same row
    Link m_pressedLink{NoLink};
    QBasicTimer m_alphaTimer;
    bool m_seeking{false};
    bool m_volumeDrag{false};
    bool m_showVolumeBar{false};      // toggled by the volume button only
    double m_volumeReveal{0};         // 0..1 slide-in progress
    QVariantAnimation* m_volumeAnim{nullptr};
    //! compact layout mute: true while the slider is held at zero by the volume glyph, and the
    //! volume (0..1) that was in use before, so a second click restores exactly that level. The
    //! slider is linear in the volume, so this is both the level and the slider position.
    bool m_muted{false};
    double m_volumeBeforeMute{0};
    bool m_showRemaining{false};
    uint64_t m_position{0};
    uint64_t m_seekPreview{0};
    //! compact layout: 0..1 growth of the seekbar and volume handles while the pointer is on them
    QVariantAnimation* m_seekHoverAnim{nullptr};
    QVariantAnimation* m_volumeHoverAnim{nullptr};
    double m_seekHover{0};
    double m_volumeHover{0};
    bool m_seekHovering{false};
    bool m_volumeHovering{false};
};
} // namespace Fooyin::Georgia
