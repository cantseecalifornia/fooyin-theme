# PATCH_2b: четыре правки после проверки фазы 2

Для агента. Применяй замены **дословно**, ничего не исследуй и не меняй сверх написанного. Файлы лежат в `src/` (если проект во вложенной папке, то `fooyin-georgia-main/src/`). Если фрагмент "Было" не находится в файле дословно (допустимы отличия только в пробелах), остановись и напиши человеку, какой именно фрагмент не совпал. Не подгоняй замену под файл.

Сборку локально не запускай. После всех замен: обнови `STATUS.md` (отметь фазу 2б), напиши отчёт по формату из AGENT_GUIDE.md и скажи человеку сделать Commit и Push (сообщение: "Phase 2b: UI fixes").

---

## Правка 1. Иконки в кнопках нижней панели по центру

Файл: `src/lowerbarwidget.cpp`, функция `LowerBarWidget::drawButton`, внутри лямбды `drawLayer`.

Причина: текст выравнивался `Qt::AlignCenter` по метрикам шрифта (а не по самому значку) и по прямоугольнику кнопки, а не по центру окружности. Теперь значок центрируется по его видимым границам на центре окружности.

**Было:**
```cpp
        p.setFont(font);
        p.setPen(iconColour);
        p.drawText(QRectF{icon == SymPause ? -0.5 : 0.0, 0, w, h}, Qt::AlignCenter, icon);
        p.restore();
```

**Стало:**
```cpp
        p.setFont(font);
        p.setPen(iconColour);
        // Centre the glyph's ink box on the circle: AlignCenter uses the font metrics, which are
        // off for this icon font. Triangles (play) are nudged right for optical balance.
        const QRectF ink = QFontMetricsF{font}.tightBoundingRect(icon);
        const double nudge = icon == SymPlay ? ink.width() * 0.08 : 0.0;
        const QPointF origin{circle.center().x() - ink.width() / 2 - ink.left() + nudge,
                             circle.center().y() - ink.height() / 2 - ink.top()};
        p.drawText(origin, icon);
        p.restore();
```

Переменная `circle` уже определена в этой лямбде выше (`const QRectF circle{half, half, w - lineW - 2, h - lineW - 1};`), её не трогай. Если `SymPlay` в этом файле называется иначе, найди имя константы в `drawButton`/`paintEvent` (она используется в строке `drawButton(p, Btn::PlayPause, ... SymPause : SymPlay)`).

---

## Правка 2. Клик по обложке работает как play/pause

Сейчас play/pause включается двойным кликом. Нужен одиночный клик по обложке.

### 2а. Файл `src/artworkwidget.h`

**Было:**
```cpp
    void mouseDoubleClickEvent(QMouseEvent* event) override;
```

**Стало:**
```cpp
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
```

**Было:**
```cpp
    QRect m_artRect;
    QPixmap m_scaled;
```

**Стало:**
```cpp
    QRect m_artRect;
    QPixmap m_scaled;
    bool m_pressOnArt{false};
```

### 2б. Файл `src/artworkwidget.cpp`

**Было:**
```cpp
void ArtworkWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    // Georgia: double click on album art toggles play/pause
    if(event->button() == Qt::LeftButton && m_artRect.contains(event->position().toPoint())) {
        m_theme->player()->playPause();
        return;
    }
    FyWidget::mouseDoubleClickEvent(event);
}
```

**Стало:**
```cpp
void ArtworkWidget::mousePressEvent(QMouseEvent* event)
{
    m_pressOnArt = event->button() == Qt::LeftButton && m_artRect.contains(event->position().toPoint());
    if(!m_pressOnArt) {
        FyWidget::mousePressEvent(event);
    }
}

void ArtworkWidget::mouseReleaseEvent(QMouseEvent* event)
{
    // A single click on the album art toggles play/pause
    if(m_pressOnArt && event->button() == Qt::LeftButton && m_artRect.contains(event->position().toPoint())) {
        m_pressOnArt = false;
        m_theme->player()->playPause();
        return;
    }
    m_pressOnArt = false;
    FyWidget::mouseReleaseEvent(event);
}

void ArtworkWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    // The second click of a quick double click arrives as a double-click event: handle it as a
    // normal press, so that every click toggles play/pause on release.
    mousePressEvent(event);
}
```

Не меняй остальные обработчики (`wheelEvent` и другие).

---

## Правка 3. Артист и название всегда в две строки (артист сверху, название снизу)

Сейчас раскладка зависит от ширины: если артист и название помещаются, они в одной строке, иначе в двух. Нужно всегда две строки.

Файл: `src/lowerbarwidget.cpp`, функция `LowerBarWidget::paintEvent`, блок `// * setLowerBarTextMetrics * //`.

**Было:**
```cpp
    const double titleW   = trackNumW + titleFm.horizontalAdvance(title.isEmpty() ? u"Ag"_s : title)
                        + 2 * gdipPad(titleFont);
    const double titleH   = titleFm.height();
    const bool oneLine    = artistW + titleW < availableW;
    const bool twoLines   = !oneLine;
```

**Стало:**
```cpp
    const double titleH   = titleFm.height();
    const bool oneLine    = false; // always two lines: artist above, title below
    const bool twoLines   = true;
```

Другие строки этого блока (`artistW`, `artistH`, `trackNumW`) не трогай, они ещё используются ниже.

---

## Правка 4. Убрать номер трека в нижней панели

Файл: `src/lowerbarwidget.cpp`.

### 4а. В `paintEvent`

**Было:**
```cpp
    const QString tracknum = playing ? trackNumber(track) : QString{};
```

**Стало:**
```cpp
    const QString tracknum = QString{}; // the track number is not shown in the lower bar
```

**Было:**
```cpp
    const bool noTrackNumber = hasLength && tracknum.isEmpty();
    const QString trackNumDisplay
        = playing && (!hasLength && tracknum.isEmpty()) ? u" – "_s : u" "_s + tracknum;
```

**Стало:**
```cpp
    const bool noTrackNumber = true;
    const QString trackNumDisplay;
```

### 4б. Функция `trackNumber` (около строки 96) теперь не используется

Чтобы не было предупреждения компилятора, добавь атрибут перед функцией.

**Было:**
```cpp
QString trackNumber(const Fooyin::Track& t)
```

**Стало:**
```cpp
[[maybe_unused]] QString trackNumber(const Fooyin::Track& t)
```

Саму функцию не удаляй.

---

## Проверка после сборки (для человека)

1. Иконки в кнопках (стоп, назад, пауза, вперёд, режим воспроизведения, громкость) стоят по центру окружностей.
2. Один клик по обложке ставит на паузу и снимает с паузы.
3. Внизу слева всегда две строки: сверху артист, под ним название. Без номера трека (было "13. The Last Day On Earth", стало "The Last Day On Earth").
4. Длинное название обрезается многоточием, а не уходит под кнопки.
