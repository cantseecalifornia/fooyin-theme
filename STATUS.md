# STATUS

Версия fooyin у пользователя: 0.15.1, обычный установщик (.exe). Подтверждено человеком
и проверено на компьютере: `D:\Program Files\fooyin\fooyin.exe`, FileVersion 0.15.1.
Официальная сборка для Windows — `fooyin-0.15.1-windows-x64.exe`
(https://github.com/fooyin/fooyin/releases/tag/v0.15.1).

Тег SDK / имя файла SDK для Windows: тег `v0.15.1`; файл `fooyin-sdk-0.15.1-windows-x64-msvc-qt6.12.zip`.
  5 760 670 байт, sha256 `6ba0d11c2f5bd53c2908e02704ff6e58d89c036689cb8bb6aa9f65524b469805`.
  Подтверждено дважды через GitHub API (`releases/tags/v0.15.1` → `assets`): имя, размер и sha256.
  Имя и хеш зашиты в `fooyin-georgia-main/.github/fooyin-sdk.env`
  (`FOOYIN_SDK_WINDOWS`, `FOOYIN_SDK_WINDOWS_SHA256`), поэтому сборка не зависит от `gh`/`jq`
  и ловит битую закачку.

Версия Qt: **6.12.0**. Подтверждено уже тремя способами, включая реальный запуск сборки:
  1) имя ассета SDK `...-qt6.12.zip`;
  2) `cmake/FooyinPackaging.cmake` строит имя как `qt${Qt6Core_VERSION_MAJOR}.${Qt6Core_VERSION_MINOR}`,
     а CI fooyin задаёт `QT_VERSION: '6.12.0'`;
  3) **из `dist/build-info.json` собранного артефакта: `"qt_min_version": "6.12.0"`** — это значение
     прочитано из настоящего `sdk-manifest.json` во время сборки. Больше не догадка.

Компилятор: MSVC 19.44.35230.0 (Visual Studio 2022, Enterprise), архитектура x64.
  Из `configure.log` реальной сборки: `The CXX compiler identification is MSVC 19.44.35230.0`,
  `cl.exe` из `.../VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64/`.
  Архитектура Qt: `win64_msvc2022_64`.

Plugin IID: `org.fooyin.fooyin.plugin/2`. Из `dist/build-info.json` и **совпадает** с IID,
  который реально экспортирует установленный `D:\Program Files\fooyin\fooyin_core.dll`
  (строка найдена в бинарнике). То есть ABI совместим.
  Совпало и с версией самого fooyin: `fooyin_min_version: 0.15.1` = установленная 0.15.1.

Ответ про плейлист (куда деть очередь): **плейлист в компактном режиме скрыт.** Ответ человека:
Playlist и Library — разные вещи, но занимают одно и то же место (правую половину окна); треки он
выбирает через кнопку **Library**, его это устраивает. Поэтому в компактном режиме обложка занимает
всё окно, плейлист не показывается, а `Library` открывает медиатеку на всё окно. При выключенном
компактном режиме старая раскладка возвращается вместе с плейлистом.

Размер окна: **да, один раз при запуске**, если окно горизонтальное (шире, чем выше). Оно становится
узким и высоким (930 x 1150, но не выше текущей высоты). Флаг `Georgia/CompactWindowApplied` в
`fooyin.conf` не даёт переопределить размер, выставленный человеком руками.

Верхняя навигация: **не меняется** (таблетку `Now Playing / Library` не делаем — решение человека),
кроме компактного режима: там кнопка `Rating` убрана (по просьбе человека, правка после 6в), а
`Biography` показывает `Playlist` (задача 5б). Системные кнопки остаются как есть, а при выключенном
компактном режиме возвращаются `Menu, Details, Library, Biography, Lyrics, Rating` — весь старый вид.

## Фазы
- [x] 0 Разведка
- [x] 1 Сборка под Windows (задача `windows-x64` **зелёная**, артефакты получены)
- [x] 2 Установка и проверка у человека (человек подтвердил: тема работает)
- [x] 2б Правки после проверки (PATCH_2b.md) — применены, закоммичено человеком (`efa2827`); зелёная сборка **не подтверждена**
- [x] 2в Скругление окна (PATCH_2c.md) — применено, закоммичено человеком (`4f99867`); зелёная сборка **не подтверждена**
- [x] 3 Флаг компактного режима + пункт в Options — компилируется после добавления `#include <QJsonObject>`
- [x] 4 Страница Now Playing (обложка на всё окно, скругление, размер окна) — компилируется
- [x] 5 Страница Library (на всё окно) — собрано (сборка зелёная после 5е)
- [x] 6а Нижняя панель: название/артист и seekbar с ручкой — собрано (сборка зелёная после 5е)
- [x] 6б Нижняя панель: кнопки столбцом — собрано (сборка зелёная после 5е)
- [x] 7 Размытый фон (Backdrop) — компилируется
- [ ] 8 Шлифовка — не начата

## Задачи 4 (TASKS_4.md)
- [x] 4а Акцентный цвет и органы управления нижней панели — правки внесены, **не собрано**
- [x] 4б Ползунок громкости виден всегда — правки внесены, **не собрано**
- [x] 4в Единый фон без швов (Lyrics и Backdrop) — правки внесены, **не собрано**
- [x] 4г Остальные разделы в стиле Lyrics — правки внесены, **не собрано**

## Задачи 5 (TASKS_5.md) — все выполнены; сборка зелёная после 5е (подтверждено человеком)

- [x] 5а Белый акцент по умолчанию для серых обложек — правки внесены, **собрано** (зелёная сборка после 5е)
- [x] 5б Раздел Playlist вместо Biography — правки внесены, **собрано** (зелёная сборка после 5е)
- [x] 5в Всегда открываться в компактном размере — правки внесены, **собрано** (зелёная сборка после 5е)
- [x] 5г Нижняя панель: кнопки крупнее, меньше пустоты — правки внесены (была красная сборка, 4 x C2065, исправлено), **собрано** (зелёная сборка после 5е)
- [x] 5д Полосы времени и громкости толще, ручка растёт при наведении — правки внесены, **собрано** (зелёная сборка после 5е)
- [x] 5е Раздел Details в компактном виде — правки внесены, **собрано** (зелёная сборка после 5е)

## Правки после 5е (блок 6)

Пожелания человека (файл `revisions.txt` в корне рабочей папки) после того, как сборка 5е стала зелёной.
Файлы правятся по одной задаче; ничего из старого поведения не удаляется (правило 6).

- [x] 6а Центровка кнопок нижней панели + курсор над динамиком + кривая громкости
  (`src/lowerbarwidget.cpp`, `src/lowerbarwidget.h`) — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6б Поиск в разделе Library печатается, список листается боковым ползунком
  (`src/librarywidget.cpp`, `src/librarywidget.h`) — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6б-доп. Toggle Mute на иконке динамика в компактной нижней панели
  (`src/lowerbarwidget.cpp`, `src/lowerbarwidget.h`) — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6в Переход из Details в библиотеку по клику на исполнителя (альбомы) и на трек (треки альбома)
  — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6г Тень вокруг обложки в Details; в `ALBUM INFORMATION` только строки
  `Year, Track, Genre, Codec, Data` — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6д Вертикальная раскладка компактного Details: шапка на фиксированной позиции, карточка растёт
  только вниз (`src/detailswidget.cpp`) — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6е Компактная нижняя панель: без подложки-кружка у кнопок, плавный hover 120 мс в обе стороны
  (`src/lowerbarwidget.cpp`, `src/lowerbarwidget.h`) — правки внесены, **не собрано** (см. заметку ниже)
- [x] 6ж Возврат прямой (линейной) шкалы громкости: кубическая кривая 6а убрана
  (`src/lowerbarwidget.cpp`, `src/lowerbarwidget.h`) — правки внесены, **не собрано** (см. заметку ниже)

**Замечание про нумерацию.** Человек попросил «выполнить задачу 6б», описав при этом работу, которая
в этом файле значится как **6г** (тень обложки + пять строк в `ALBUM INFORMATION`). Пункт **6б**
(«Поиск в разделе Library печатается, список листается боковым ползунком») — это другая задача, она
**не выполнялась** и оставалась невыполненной до этой сессии. Человек подтвердил: отметить надо 6г.
**В этой сессии 6б выполнена** (иконка динамика + поиск и ползунок в Library), 6г и 6д уже были
отмечены раньше.

## Заметки (только то, что нужно помнить следующей сессии)

### Задача 5б: раздел Playlist вместо Biography (сделано, локально не собрано)

Пять файлов: `georgiatheme.h/.cpp` (состояние), `topmenuwidget.cpp/.h` (кнопка), `mainpanelwidget.cpp`
(видимость и геометрия), `playlistwidget.cpp` (оформление). Старое поведение Biography не удалено:
при выключенном компактном режиме кнопка и панель возвращаются как были.

1. **`georgiatheme.h/.cpp` — новое состояние `playlistShown()`/`setPlaylistShown()`** по образцу
   `detailsShown`/`lyricsShown` (поле `bool m_playlistShown{false}` рядом с `m_lyricsShown`).
   `setPlaylistShown(true)` закрывает конкурирующие страницы: снимает `m_detailsShown` и
   `m_lyricsShown`, ставит `m_sidePanel = SidePanel::Playlist`. Взаимное исключение обеспечено во все
   стороны: `setDetailsShown(true)` и `setLyricsShown(true)` сбрасывают `m_playlistShown`;
   `toggleSidePanel` (Library/Biography) сбрасывает его; остановка воспроизведения
   (`handlePlayState`) тоже. `setCompactMode` при **включении** уводит `SidePanel::Biography` в
   `Playlist` (в компактном режиме у Biography больше нет кнопки, панель осталась бы открытой без
   способа её закрыть), при **выключении** сбрасывает `m_playlistShown`.
2. **`topmenuwidget.cpp/.h`** — новый метод `updatePanelButtons()` переименовывает **ту же кнопку** в
   `m_buttons` (`btn.key`/`btn.label`: `Biography` → `Playlist` и обратно), поэтому она остаётся на
   своём месте и в том же центрированном ряду — отдельная кнопка не добавлялась. Вызывается в
   конструкторе после сборки `m_buttons` и по сигналу `compactModeChanged`. В `openMenu` добавлена
   ветка `"Playlist"_L1`: `setPlaylistShown(!playlistShown())`, то есть повторный клик возвращает
   обложку; ветка `"Biography"_L1` не тронута. Подписка на `Backdrop::changed` уже была.
3. **`mainpanelwidget.cpp`, `updatePanels`** — `playlistPage = compact && playlistShown() && !details`;
   `showPlaylist = (!compact && !details && side == Playlist) || playlistPage`. На странице
   `Playlist` плейлист получает `rect()` (вся область между панелями), обложка скрывается
   (`!details && !fullLibrary && !playlistPage`); `half` поднят наверх, чтобы не объявлять дважды.
   В `resizeEvent` та же формула: на странице — `rect()`, иначе правая половина. `placeLyrics()`
   и `FadeOverlay` работают как раньше.
4. **`playlistwidget.cpp`, оформление в стиле Library/Lyrics** — фон `m_theme->backdrop()->paint(p, this)`
   вместо `fillRect(rect(), pal.p("bg"))`; подписки на `Backdrop::changed` и `compactModeChanged`
   добавлены в конструктор. Цвета из `glassstyle.h`: текст `Glass::text()`, заголовок альбома/артист
   `Glass::secondaryText()`, длительность/жанр/инфо `Glass::mutedText()`, разделители `Glass::line()`,
   полоса прокрутки `Glass::scrollbar()`, наведение строки `Glass::hover()`. Играющий трек —
   `Glass::rowAccent(accent)` (акцент с альфой 60) плюс боковая отметка `accent`; акцент —
   `m_theme->compactAccent()`. Макет списка не тронут: `updateGeometry()`/`rebuild()`, заголовки,
   диски, drag&drop, двойной клик (`mouseDoubleClickEvent` → `playIndex`) — всё как было.
   В `drawPlman` в компактном режиме полоса заголовка — `Glass::hover()`; в `drawScrollbar`
   компактная ветка отдаёт `Glass::scrollbar()` без учёта наведения.

**Проверка include (обязательная по `TASKS_5.md`).** Классы, использованные как полный тип, и их
заголовки в правленых файлах:
- `Backdrop` (вызов `paint`, `Backdrop::changed`) — добавлен `#include "backdropwidget.h"` в
  `playlistwidget.cpp`; в `topmenuwidget.cpp` он уже был. До этого тип приходил только
  forward-объявлением через `georgiatheme.h`, чего для вызова метода недостаточно.
- `Glass` — добавлен `#include "glassstyle.h"` в `playlistwidget.cpp`.
- `GeorgiaTheme` (`compactMode()`, `compactAccent()`, `playlistShown()`, сигнал
  `compactModeChanged`) — `#include "georgiatheme.h"` был в обоих `.cpp`.
- `QColor` — добавлен явный `#include <QColor>` в `playlistwidget.cpp`; в `georgiatheme.cpp`/`.h`
  он уже был (с 4а).
- `QFont`, `QFontMetricsF`, `QPen`, `QPointF`, `QRect`, `QRectF`, `QSize`, `QPixmap`, `QVariant` —
  добавлены явные include в `playlistwidget.cpp` (раньше приходили транзитивно через `<QPainter>` и
  `playlistwidget.h`; теперь не полагаемся на это). Все эти типы там используются как полные.
- `QRect` в `mainpanelwidget.cpp` (`QRect{half, 0, ...}`) — добавлен `#include <QRect>`.
- `Palette` — через `georgiatheme.h` → `colorengine.h`, как и раньше.
- `QObject::connect`, `qOverload` — из `<QtGlobal>` через любой Qt-заголовок.
- `Playlist`, `PlaylistHandler`, `CurrentPlaylistController`, `CoverProvider`, `Track` — заголовки
  уже были; новых типов fooyin не вводилось, API не выдумывался.
Новых полей в `.h`, кроме `m_playlistShown`, нет; в `topmenuwidget.h` добавлено только объявление
`updatePanelButtons()`.

**Что НЕ проверено.**
- Компиляция и линковка 5б на GitHub не запускались; локально сборка запрещена (правило 2).
  В частности не проверено, что переименование `btn.key` в `m_buttons` до первого `layoutButtons()`
  компилируется так, как задумано (арифметика и порядок вызовов проверены только чтением).
- Визуально не проверено главное: выглядит ли список в одном стиле с Library, читается ли светлый
  текст на светлых обложках, видна ли боковая отметка акцентом у играющего трека.
- Не проверено, не «перепрыгивает» ли кнопка `Playlist` в центрированном ряду: её ширина считается
  из подписи (`sizeFor`), а `Playlist` шире `Biography`, поэтому ряд кнопок может сдвинуться влево.
  Ширина верхней панели при этом не меняется, обрезки по правому краю не ожидается.
- Не проверено переключение компактного режима на лету: кнопка переименовывается по
  `compactModeChanged`, но `setCompactMode()` эмитит сигнал только при реальном изменении значения.
- Не проверено, что `QPalette`/стили fooyin не перебивают прозрачный фон списка: у
  `PlaylistWidget` стоит `Qt::WA_OpaquePaintEvent` (он был и раньше, до 5б).
- Commit и Push — за человеком.

### Что было до правки 5б (для отката)

`georgiatheme.h/.cpp`: не было `playlistShown()`/`setPlaylistShown()`/`m_playlistShown`;
`setLyricsShown`/`setDetailsShown`/`toggleSidePanel`/`handlePlayState` не трогали плейлист;
`setCompactMode` только вызывал `m_backdrop->refresh()`.
`topmenuwidget.cpp/.h`: не было `updatePanelButtons()`, констант `BiographyKey`/`PlaylistKey`,
ветки `"Playlist"_L1` в `openMenu` и подписки на `compactModeChanged`.
`mainpanelwidget.cpp`: `showPlaylist = !compact && !details && side == SidePanel::Playlist;`
без `playlistPage`; `m_artwork->setVisible(!details && !fullLibrary)`; `half` объявлялся внутри
`if(m_library)`; `m_playlist->setGeometry(half, 0, width() - half, height())` без ветки страницы;
`#include <QRect>` отсутствовал.
`playlistwidget.cpp`: `paintEvent` начинался с `p.fillRect(rect(), pal.p(u"bg"_s));`; все цвета строк,
заголовков и дисков брались из `pal`; в конструкторе не было подписок на `Backdrop::changed` и
`compactModeChanged`; `#include "backdropwidget.h"`, `"glassstyle.h"`, `QColor`, `QFont`,
`QFontMetricsF`, `QPen`, `QPixmap`, `QPointF`, `QRect`, `QRectF`, `QSize`, `QVariant` отсутствовали.
Откат = вернуть эти строки и удалить перечисленные include/поля/методы/подписки.


### СБОРКА КОМПАКТНОГО РЕЖИМА: ДВЕ КРАСНЫЕ СБОРКИ, ОБЕ C2676 (исправлено)

**Настоящая причина (диагноз человека, подтверждён): в `lowerbarwidget.cpp` не был подключён
`#include <QJsonObject>`.** Класс приходил в файл только forward-объявлением через `fywidget.h`
(в `lowerbarwidget.h` метод объявлен как `saveLayoutData(QJsonObject& layout)` — для **ссылки** в
объявлении forward-объявления достаточно, поэтому заголовок компилировался). Ошибка вылезала только в
`.cpp`, где у `QJsonObject` вызывается `operator[]`. **Тип ключа здесь ни при чём.**

```
src/lowerbarwidget.cpp(186): error C2676: binary '[': 'QJsonObject'
does not define this operator or a conversion to a type acceptable to the predefined operator
```

**Моя ошибка во второй сборке (коммит `de8ce05`).** Я решил, что дело в типе ключа, и заменил
`layout[QString::fromLatin1(CompactLayoutKey)]` на `layout["CompactLayout"_L1]`. Это не помогло:
сборка упала **с тем же текстом**, потому что `_L1`-литерал тоже не помогает без полного типа.
Правка била не в ту цель. Доказательство, что тип ключа невиновен: `mainpanelwidget.cpp` использует
ровно такое же `layout["..."_L1]` и компилируется — потому что там `#include <QJsonObject>` есть
(строка 15). То же в `librarywidget.cpp`, `playlistwidget.cpp`, `detailswidget.cpp`,
`biographywidget.cpp`, `lyricswidget.cpp`, `topmenuwidget.cpp`, `georgiatheme.cpp` — во **всех**
файлах проекта, работающих с `QJsonObject`, этот заголовок подключён. `lowerbarwidget.cpp` был
единственным исключением.

**Исправление (третья попытка, минимальная):** добавлен `#include <QJsonObject>` в блок включений
`lowerbarwidget.cpp` рядом с `#include <QMouseEvent>`. Строка `layout["CompactLayout"_L1]` оставлена
как есть. Ложный комментарий про «`_L1` обязателен» из файла убран.

**Что красные сборки всё-таки успели проверить (это не догадки, а порядок шагов из лога):**
- `[1/20] Automatic MOC` и `[7/20] mocs_compilation.cpp` прошли → новый класс `Backdrop` с `Q_OBJECT`
  корректно регистрируется AUTOMOC, заголовок добавлен в `SOURCES` правильно.
- Прошли компиляцию: `backdropwidget.cpp` ([5/20]), `artworkwidget.cpp` ([6/20]),
  `georgiaplugin.cpp` ([11/20]), `georgiatheme.cpp` ([14/20]) — то есть размытый фон, обложка на всё
  окно, флаг компактного режима, размер окна и миграция `Georgia.fyl` компилируются.
- `lowerbarwidget.cpp` упал **только** на строке 186: всё остальное в этом файле, включая
  `paintCompact`, `drawCompactButton`, `metrics()` и всю арифметику сикбара, компилятор принял.
- `configure.log` чистый: Qt 6.12.0, MSVC 19.44.35230.0, `Qt6Qml.dll` найден и пакуется.

**Что НЕ проверено до сих пор** (сборка останавливалась на 10-м шаге из 20):
- `mainpanelwidget.cpp` — правки `updatePanels` / `resizeEvent` / `placeLyrics`.
- `topmenuwidget.cpp` — размытый фон и пункт «Compact mode» в `Options`.
- Линковка и упаковка `.fyplugin`.

**Аудит остальных файлов на такую же проблему (сделан по просьбе человека).** Проверены
`lowerbarwidget.cpp`, `georgiaplugin.cpp`, `mainpanelwidget.cpp`, `topmenuwidget.cpp`,
`artworkwidget.cpp`, `backdropwidget.cpp`, `georgiatheme.cpp`: искали тип, который используется как
**полный** (вызов метода, оператор, создание объекта), но чей заголовок не подключён. Результат:
- `QJsonObject` — теперь подключён везде, где нужен (в т.ч. в `lowerbarwidget.cpp`).
- `georgiaplugin.cpp` использует `QByteArray` (`QFile::readAll()`) и `QIODevice`
  (`QIODevice::ReadOnly`) без явных include — но этот файл **успешно скомпилировался** в обеих
  сборках (шаг 11/20), значит типы приходят транзитивно. Не трогаем.
- `georgiatheme.cpp` использует `QVariantMap` без явного include — файл тоже **скомпилировался**
  (шаг 14/20). Не трогаем.
- `lowerbarwidget.h` объявляет `QJsonObject&` без include — для ссылки forward-объявления достаточно,
  и заголовок компилируется. По правилу «минимальные правки» не трогаем.
- `QImage`, `QColor`, `QFont`, `QRectF`, `QPen`, `QVariant`, `QSize`, `QPoint` и подобные в этих
  файлах приходят транзитивно из `<QPainter>`, `<QWidget>`, `<QFont>`. Текстовый поиск помечает их
  как «без заголовка», но это ложные срабатывания: те же типы используются в старом коде этих
  файлов, который компилировался годами.

Вывод аудита: **других пропущенных include, подтверждённых компилятором, нет.** Единственная
доказанная проблема — `QJsonObject` в `lowerbarwidget.cpp`, она исправлена.

### Компактный режим, размытый фон и сикбар: сделано в этой сессии

Упрощение плана по просьбе человека: таблетку `Now Playing / Library` не делаем, верхнюю навигацию
(`Details, Library, Biography, Lyrics, Rating`) не трогаем. Доделываем только компактный режим,
размытый фон и сикбар.

**Новый файл `src/backdropwidget.h/.cpp` — класс `Backdrop` (размытый фон).**
Владеет кэшем размытия, живёт в `GeorgiaTheme` (`std::unique_ptr<Backdrop> m_backdrop`, **без**
QObject-родителя, иначе двойное удаление). Размытие — та же схема, что была в
`LyricsWidget::updateBlurredCover`: 24x24 → 12x12 → 48x48, `SmoothTransformation`. Ключевое решение:
контейнер-виджет **не нужен**. Три панели раскладки остаются отдельными виджетами, и каждая рисует
**свою полосу** одного общеоконного изображения: `Backdrop::paintBand` берёт `widget->mapTo(window)`,
строит прямоугольник в координатах окна и рисует его со сдвигом `-origin`. Затемнение —
`QColor{0,0,0,150}` рисуется каждой панелью в своих границах, швов не видно, потому что затемнение
равномерное. Кроссфейд при смене трека — `QVariantAnimation` 350 мс: старый кадр непрозрачный, новый
проявляется поверх. Сигнал `Backdrop::changed` заставляет панели перерисоваться.

**`GeorgiaTheme`.** Настройка `Georgia/CompactMode` (по умолчанию **включена**), `compactMode()`,
`setCompactMode()`, сигнал `compactModeChanged()`, `backdrop()`. Подписка на `coverChanged` вызывает
`m_backdrop->refresh()`.

**`ArtworkWidget` (страница Now Playing).** В компактном режиме обложка занимает всю панель с
отступом 20 px (вписывается целиком, `Contain`), рисуется со скруглением 12 px
(`QPainterPath::addRoundedRect` + `setClipPath`). Сплошная подложка, тени обложки, `middleShadow` и
заглушка «нет обложки» в компактном режиме не рисуются — иначе они перекрыли бы фон.

**`MainPanelWidget`.** `showPlaylist = !compact && ...` — в компактном режиме плейлист скрыт
(ответ человека: треки выбираются через `Library`). `fullLibrary = showLibrary && (compact ||
libraryFullLayout())` — библиотека на всё окно. `resizeEvent` даёт обложке `rect()` вместо левой
половины. `Details`, `Library`, `Biography`, `Lyrics` работают как раньше.

**`LowerBarWidget` (сикбар и кнопки).** Компактная панель — 170 px вместо 120, рисуется отдельной
функцией `paintCompact`; старая отрисовка не тронута. Сверху вниз: название (жирное, почти белое),
артист (серо-голубой `#A8B4C4`), тонкая полоса сикбара 4 px с круглой ручкой 7 px, по краям той же
строки — текущее время слева и длительность справа, ниже ряд кнопок по центру. Ширина сикбара
считается по образцу максимально широкого времени для этого трека (`00:00`, либо `0:00:00` после
часа), иначе полоса дёргалась бы каждую секунду.
`inSeekbar` в компактном режиме принимает широкую полосу вокруг тонкой линии (±12 px), чтобы по ней
можно было попасть. Кнопки: `PlaybackOrder` (shuffle/repeat, уже был реализован), `Prev`,
`PlayPause`, `Next`, `Volume`; `Stop` в компактный ряд не входит. Кнопка паузы — акцентный круг
(`gr.progressBarFill`), остальные — только значок. Кнопки центрируются по ink-box, как в фазе 2б.

**`GeorgiaPlugin`.** Размер окна: если активна раскладка Georgia и окно горизонтальное, один раз
задаётся узкий высокий размер (`height = min(текущая * 1.25, 1150)`, `width = height * 930/1150`).
Флаг `Georgia/CompactWindowApplied` не даёт переопределять размер, выставленный человеком руками.
Раскладка регистрируется с высотой нижней панели из `LowerBarWidget::CompactHeight` и с маркером
`CompactLayout`; устаревший `Georgia.fyl` (без маркера) удаляется, иначе fooyin взял бы старую
высоту 120. **Важно:** у человека уже лежит `Georgia.fyl` от прошлой сборки — при первом запуске он
будет заменён автоматически, вручную удалять не нужно.

**`CMakeLists.txt`:** добавлены `src/backdropwidget.cpp/.h` в `SOURCES`.

**Что НЕ проверено (важно).**
- Первая сборка была **красной** (одна ошибка C2676, исправлена — см. заметку выше). После правки
  сборка ещё **не перезапускалась**. Локально собрать нельзя (правило 2), компилятора в песочнице нет.
- Часть файлов эта сборка не успела проверить: `mainpanelwidget.cpp` и `topmenuwidget.cpp` (сборка
  остановилась раньше), а также линковка и упаковка `.fyplugin`. Перечитаны вручную, но не собраны.
- Не проверено визуально: как именно ложится размытый фон под тремя панелями, не видно ли швов на
  стыках, читается ли текст на светлых обложках.
- Не проверено, применится ли новый `Georgia.fyl` и не останется ли у человека старая высота панели.
- Не проверено, срабатывает ли однократное изменение размера окна (флаг `CompactWindowApplied`).
- Кнопка «во весь экран» из референса **не добавлена**: в fooyin нет готового действия в нижней
  панели, а выдумывать API нельзя. Максимум окна по-прежнему доступен двойным кликом по верхней
  панели и системной кнопкой.


### Состояние репозитория
- Репозиторий (корень git): `E:\fooyin-work\fooyin-theme`, remote
  `https://github.com/cantseecalifornia/fooyin-theme.git`, ветка `main`.
  Исходники плагина — в подпапке `fooyin-georgia-main/`.
- Всё, что описано ниже, **уже закоммичено и запушено человеком** (коммит `e092f896`,
  сообщение `update`) и **проверено реальным запуском на GitHub Actions** — запуск №1,
  id `47567101922`.

### ГЛАВНОЕ: сборка не запускалась НИКОГДА (исправлено и проверено)
GitHub читает workflow только из `.github/workflows/` **в корне репозитория**. Раньше workflow
лежали в `fooyin-georgia-main/.github/workflows/`, то есть GitHub их не видел вообще
(у репозитория было 0 запусков). Поэтому «красных сборок» не было — не было ни одной.
Исправлено переносом в корень (`git mv`), исходники остались в `fooyin-georgia-main/`,
для `run:`-шагов задан `defaults.run.working-directory`.

### Результат фазы 1 (проверено по артефакту, не по предположению)
Запуск https://github.com/cantseecalifornia/fooyin-theme/actions/runs/47567101922

- Задача **`windows-x64` — success**. Все 9 шагов зелёные.
  Сборка заняла ~2.5 минуты. `[19/19] Linking CXX shared module fyplugin_georgia.dll`,
  затем `-- Created .../build/fooyin-georgia-windows-x64.fyplugin`.
- Никаких правок кода для MSVC **не потребовалось**: приложения Б (`/utf-8`, `NOMINMAX`,
  `WIN32_LEAN_AND_MEAN`, `_USE_MATH_DEFINES`) хватило. Ни `#include <random>`, ни других
  include добавлять не пришлось.
- Артефакт `fooyin-georgia-windows-x64` (4 546 856 байт) содержит:
  `dist/fooyin-georgia-windows-x64.fyplugin` (2 274 371 Б),
  `dist/fyplugin_georgia-windows-x64.dll` (2 827 264 Б),
  `dist/build-info.json`, `dist/SHA256SUMS`, `configure.log`, `build.log`,
  `build/CMakeFiles/CMakeConfigureLog.yaml`.
  Логи загрузились, `if: always()` работает.
- Проверено на артефакте: PE32+ x64 (`Machine 0x8664`), таблица импорта разобрана вручную;
  `.fyplugin` — валидный zip с раскладкой, которую понимает установщик fooyin
  (`windows-x64/fyplugin_georgia.dll` + `LICENSE`, `README.md`, `licenses/`);
  sha256 в `SHA256SUMS` сходятся с фактическими файлами; DLL внутри `.fyplugin` байт-в-байт
  совпадает с `dist/fyplugin_georgia-windows-x64.dll`.

### Две ловушки, которые могли сорвать сборку (обе обойдены, проверено запуском)
1. **Qt6Qml.** Плагин линкует `Qt6::Qml`, а `install-qt-action` по умолчанию ставит только
   `qtbase`, и `qtdeclarative` в него **не входит**. В задаче стоит
   `archives: qtbase qtdeclarative`. Проверено на реальном `Updates.xml` для 6.12.0:
   `qtdeclarative` входит в базовый пакет `qt.qt6.6120.win64_msvc2022_64`.
2. **Совместимость aqtinstall.** У Qt 6.11+ на Windows другой расклад каталогов
   (`.../desktop/qt6_6120/qt6_6120_msvc2022_64/...`). Последний **релиз** `aqtinstall` — 3.3.0
   (2 июня 2025) — этого расклада не знает; поддержку добавил только коммит
   `8c3695d4a4e1ceabf6a74dc6c79681656dc6b74b` («Support Qt 6.11+ for Windows x64»), который
   пиннит и сам fooyin. В задаче задан `aqtsource` с этим коммитом. Без него шаг установки Qt
   падает с «The packages ... were not found».

### НАЙДЕНО ПОСЛЕ СБОРКИ: плагин не загрузился бы в fooyin (исправлено)
Это главная находка фазы 1. Собранный плагин **импортирует `Qt6Qml.dll`**, а сборка fooyin для
Windows его **не содержит**:
- `Qt6Qml.dll` отсутствует во всём `D:\Program Files\fooyin` (проверено рекурсивным поиском);
- его нет и в `System32`;
- fooyin.exe импортирует только `Qt6Core/Gui/Network/Widgets`;
- **ни один** из 35 официальных плагинов fooyin его не импортирует (проверено разбором всех
  `fyplugin_*.dll`), в них вообще нет Qml.

Причина: `src/colorengine.cpp` выполняет цветовой движок Georgia в `QJSEngine`, а `QJSEngine`
живёт в модуле Qml. Значит, без `Qt6Qml.dll` рядом плагин не загрузился бы с ошибкой
«The specified module could not be found» — и человек увидел бы «плагин есть, но не работает».

Исправление (внесено и **проверено сборкой** — запуски №2 и №3, оба зелёные):
- в `CMakeLists.txt` `create_fooyin_plugin_bundle` получил `RUNTIME_FILES` с `Qt6Qml.dll`
  (путь вычисляется из `Qt6::Qml`, с запасным вариантом — рядом с `Qt6::Core`), так что DLL
  едет **внутри** `.fyplugin` в папке `windows-x64/`;
- в workflow шаг «Collect release files» теперь **проверяет содержимое** `.fyplugin` и падает,
  если `windows-x64/Qt6Qml.dll` не попал внутрь, — чтобы регрессия не прошла молча;
- рядом с отдельным `.dll` в `dist/` теперь кладётся `Qt6Qml.dll` для запасного пути установки.
- Почему это сработает: fooyin зовёт `SetDefaultDllDirectories` (`src/app/main.cpp`) и затем
  `AddDllDirectory` для папки каждого плагина (`PluginManager::registerPluginDirectory`), поэтому
  DLL рядом с плагином находится при загрузке. `Qt6Qml.dll` из Qt 6.12 зависит только от
  `Qt6Core` (который fooyin несёт) плюс системные библиотеки.
- **Проверено:** шаг «Collect release files» в запуске №2 (`47569143493`, коммит `10921e0`) и
  №3 (`47569367834`) прошёл успешно, то есть встроенная проверка подтвердила наличие
  `windows-x64/Qt6Qml.dll` в архиве. Артефакт вырос с 4 546 856 до **8 876 193 байт** — ровно
  на размер Qt6Qml.dll, что подтверждает: DLL теперь внутри.

### ИТОГ: фаза 1 закрыта, все проверки зелёные
Запуски после правок: №2 `47569143493` (коммит `10921e0`) и №3 `47569367834` (коммит `836546d`) —
**оба `success`**, в каждом ровно одна задача `windows-x64`, все 9 шагов зелёные, ~2.5 минуты.
Linux-задача больше не запускается (`total_count: 1` в списке задач). Незакоммиченным на момент
проверки оставался только `STATUS.md`.

**Фаза 2 закрыта человеком:** плагин установлен, тема работает. Этап А завершён.

### Фаза 2б: четыре правки из PATCH_2b.md применены (локально не собрано)
Применены все четыре замены дословно, без отклонений; фрагменты «Было» нашлись в файлах
один в один (отличий не было даже в пробелах).

1. `src/lowerbarwidget.cpp`, `LowerBarWidget::drawButton`, лямбда `drawLayer`: значок больше
   не рисуется через `Qt::AlignCenter` по прямоугольнику кнопки, а центрируется по своему
   ink-box (`QFontMetricsF::tightBoundingRect`) на центре окружности `circle`; для `SymPlay`
   добавлен сдвиг вправо `ink.width() * 0.08`.
2. `src/artworkwidget.h/.cpp`: play/pause теперь по **одиночному** клику по обложке.
   Добавлены `mousePressEvent`/`mouseReleaseEvent` и поле `bool m_pressOnArt{false}`;
   `mouseDoubleClickEvent` вызывает `mousePressEvent(event)`, чтобы второй клик
   быстрого двойного не терялся. `wheelEvent` и остальные обработчики не тронуты.
3. `src/lowerbarwidget.cpp`, `paintEvent`, блок `// * setLowerBarTextMetrics * //`:
   `const bool oneLine = false; const bool twoLines = true;` — артист и название
   всегда в две строки. Строку `titleW` удалили (по патчу), `artistW`, `artistH`,
   `trackNumW` не тронуты и используются ниже.
4. `src/lowerbarwidget.cpp`: номер трека убран — `tracknum` всегда пустой,
   `noTrackNumber = true`, `trackNumDisplay` пустой; функция `trackNumber` помечена
   `[[maybe_unused]]` и оставлена в файле.

Изменены только `src/lowerbarwidget.cpp`, `src/artworkwidget.cpp`, `src/artworkwidget.h`.
Локальная сборка не запускалась (правило 2). Commit и Push — за человеком
(сообщение: «Phase 2b: UI fixes»).

### Фаза 2в: три правки из PATCH_2c.md применены (локально не собрано)
Скругление углов безрамочного окна на Windows 11 через DWM. Все три фрагмента «Было» нашлись
в файлах дословно, отличий не было даже в пробелах. Замены применены ровно по патчу.

1. `src/georgiaplugin.cpp`, начало файла: добавлен `#include <QEvent>`; под `#ifdef Q_OS_WIN` —
   `#include <windows.h>` и `<dwmapi.h>`; в `namespace {` перед `splitterState(...)` вставлен
   класс `RoundedCornersFilter` (`eventFilter` на `QEvent::Show`, `DwmSetWindowAttribute` с
   `DWMWA_WINDOW_CORNER_PREFERENCE = 33` и `DWMWCP_ROUND = 2`). Числа заданы явно, от версии
   Windows SDK не зависят. Функция `splitterState` не тронута.
2. `src/georgiaplugin.cpp`, `GeorgiaPlugin::initialise`: сразу после
   `mainWindow->setWindowFlag(Qt::FramelessWindowHint, true)` под `#ifdef Q_OS_WIN` добавлена
   строка `mainWindow->installEventFilter(new RoundedCornersFilter(mainWindow));`. Условие
   `georgiaActive && hideTitleBar` и цикл по `topLevelWidgets()` не менялись.
3. `CMakeLists.txt`: внутрь существующего `if(WIN32)` добавлена строка
   `target_link_libraries(georgia PRIVATE dwmapi)`; блок `if(MSVC)` и всё остальное оставлено
   как было. Смешения форм `target_link_libraries` (с ключевым словом и без) в файле нет:
   других вызовов `target_link_libraries` для цели `georgia` в `CMakeLists.txt` нет.

Изменены только `src/georgiaplugin.cpp` и `CMakeLists.txt`. Локальная сборка не запускалась
(правило 2), на компьютер человека ничего не устанавливалось (правило 1). Commit и Push — за
человеком (сообщение: «Phase 2c: rounded window corners»).

Ожидаемое поведение: на Windows 11 углы скруглённые (радиус задаёт система, ~8 px); на Windows 10
вызов DWM ничего не делает и углы остаются квадратными — это нормально. Если после сборки углы
остались квадратными, нужен скриншот: возможно, этот тип безрамочного окна игнорирует системный
параметр.

### ПРАВКА ПОСЛЕ ПЕРВОГО ЗАПУСКА: Linux-задача отключена
В том же запуске задача **`linux-x64` упала** (шаг «Set up build environment and fooyin SDK»),
из-за чего весь запуск помечен `failure`, хотя `windows-x64` был зелёный. Причина:
`setup-build.sh` запушен с правами `100644` (не исполняемый), а Linux-задача вызывает его как
программу — `.github/scripts/setup-build.sh ...` → `Permission denied`. Это было в репозитории
с самого начала, просто workflow раньше не запускался.

Права были исправлены (`git update-index --chmod=+x`), но **в коммит `10921e0` это не попало**:
в индексе файл снова `100644`. Сейчас это безвредно, потому что задача `linux-x64` **по просьбе
человека отключена** — весь её блок закомментирован в `build.yml`, инструкция по включению
обратно записана там же в комментарии. Теперь в workflow осталась только задача `windows-x64`.

**Если Linux-задачу будут включать обратно, сначала повторить `git update-index --chmod=+x
fooyin-georgia-main/.github/scripts/setup-build.sh`** и убедиться, что `git ls-files -s` показывает
`100755` уже после коммита, иначе она снова упадёт с `Permission denied`.

### Что НЕ проверено
- Фаза 2 закрыта: человек подтвердил, что плагин грузится и тема работает.
- Правки фазы 2б **нигде не собирались и не проверялись**: ни локально (запрещено, правило 2),
  ни на GitHub (человек ещё не сделал Commit и Push). Все четыре замены применены, но
  компилируются ли они — «не проверено».
- Правки фазы 2в (скругление углов) тоже **не собирались и не проверялись** по той же причине.
  Отдельно не проверено: найдётся ли `dwmapi` в Windows SDK на раннере, и применится ли
  `DWMWA_WINDOW_CORNER_PREFERENCE` к этому безрамочному окну (проверяется только скриншотом
  человека на Windows 11).
- Точная patch-версия `sdk-manifest.json` теперь известна из `build-info.json` (6.12.0).
- Локальная сборка не запускалась и запрещена (правило 2). На компьютер человека ничего
  не устанавливалось и не скачивалось (правило 1).
- Первый запуск (`47567101922`, коммит `e092f89`) упал из-за linux-x64; начиная с №2 всё зелёное.

### Мелочи, которые пригодятся дальше
- `qtdeclarative` в базовом пакете Qt 6.12 — то есть Qml ставится вместе с qtbase,
  отдельный `modules:` не нужен.
- `package_plugin` пишет `.fyplugin` в `build/`, а не в `build/bundle/`.
- В `.fyplugin` плагин лежит как `windows-x64/fyplugin_georgia.dll`; установщик fooyin
  (`src/core/plugins/plugininstaller.cpp`) сам выбирает из архива папку под свою платформу.
- Раскладка для установки у человека: `%LOCALAPPDATA%\fooyin\plugins\`
  (у человека эта папка уже существует).
- `%APPDATA%\fooyin` — это база (`fooyin.db`), а `%LOCALAPPDATA%\fooyin` — конфиг, плагины
  и раскладки.

### Задача 4а: акцентный цвет и органы управления нижней панели (сделано, локально не собрано)

Сделана только задача 4а из `TASKS_4.md`. Задачи 4б, 4в, 4г не начаты.

1. **`georgiatheme.h/.cpp` — два новых метода рядом с `compactMode()`:**
   - `QColor compactAccent() const` — берёт `palette().g(u"progressBarFill"_s, fallback)`, переводит в
     HSL и возвращает яркий насыщенный вариант: `s = clamp(s, 0.55, 0.90)`, `l = clamp(l, 0.58, 0.74)`.
     Если `h < 0` или `s < 0.28` (серая обложка, нет пригодного тона) — светло-голубой фолбэк
     `{160, 210, 245}`. Сигнатура `palette().g(key, fallback)` совпала с той, что используется в
     `lowerbarwidget.cpp`, так что вызов оставлен как в задании.
   - `static QColor onAccent(const QColor& accent)` — `accent.lightnessF() > 0.5` ? `{16, 24, 32}` :
     `{255, 255, 255}`.
2. **`lowerbarwidget.cpp`, `paintCompact`:** `pal.g(u"progressBarFill"_s, ...)` заменён на
   `m_theme->compactAccent()` (одна переменная `accent` на всю функцию). Заполненная часть сикбара —
   акцент вместо белого; ручка — акцент, при перетаскивании `accent.lighter(130)`; незаполненная часть
   осталась `QColor{255, 255, 255, 60}`; строка громкости — `accent`. Подписи времени, название и
   артист не тронуты (остались белый и серо-голубой).
3. **`lowerbarwidget.cpp`, `drawCompactButton`:** значки неплейных кнопок (назад, вперёд, режим,
   громкость) теперь окрашены акцентом; при наведении `accent.lighter(115)`, при нажатии
   `accent.lighter(130)` — вместо белого. У кнопки play/pause заливка круга — акцент, значок —
   `GeorgiaTheme::onAccent(accent)`, а под кругом нарисован эллипс на 2 px больше с
   `QColor{0, 0, 0, 90}`, чтобы кнопка отделялась от тёмного фона. Белая подсветка значка громкости
   по `m_showVolumeBar` убрана (она противоречила пункту 2 задания).
4. `lowerbarwidget.cpp`: локальная `const Palette& pal` в `paintCompact` и `drawCompactButton` больше
   не нужна и удалена (в `paintEvent` и `drawButton` переменная `pal` осталась, она ещё используется).

**Проверка include (обязательная по `TASKS_4.md`).** Использованные как полный тип классы:
`QColor` в `georgiatheme.cpp`/`.h`/`lowerbarwidget.cpp` — добавлен явный `#include <QColor>` во все три
файла (раньше приходил транзитивно; теперь не полагаемся на это). `std::clamp` в `georgiatheme.cpp` —
добавлен `#include <algorithm>` (в файле его не было; `std::max` в строке 304 работал транзитивно
через другие заголовки). `GeorgiaTheme` в `lowerbarwidget.cpp` — `#include "georgiatheme.h"` уже был.
`Palette` там же — приходит через `georgiatheme.h` (он включает `colorengine.h`), и после удаления
локальной `pal` из компактных функций `Palette` в них больше не упоминается. `QPointF`, `QRectF`,
`QFontMetricsF`, `QPainter` — уже подключены (`<QPainter>`, `<QPainterPath>`).
`QFontMetricsF`/`QPointF` в `georgiatheme.cpp` не используются, там только `QColor` и `std::clamp`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Phase 4a: compact accent colour and lower bar controls»).

**Что НЕ проверено.**
- Компиляция и линковка задачи 4а не проверялись ни локально, ни на GitHub.
- Визуально не проверено: читается ли акцент на светлых, тёмных и серых обложках; достаточно ли
  тёмной обводки вокруг круга play/pause; как выглядит ручка сикбара при перетаскивании.
- Порог `s < 0.28` для «серой» обложки и границы `clamp` взяты из задания, на реальных обложках
  не подбирались.

### Задача 4б: ползунок громкости виден всегда (сделано, локально не собрано)

Правки только в `src/lowerbarwidget.cpp`; `.h` не менялся (использован существующий `compact()`).
Обычный (некомпактный) режим не тронут: `paintEvent` → `if(m_compact) ... return;`, значит его ветка
с анимацией `m_volumeReveal` и автоскрытием осталась как была.

1. **`paintCompact` — полоса громкости рисуется всегда.** Условие `if(m_volumeReveal > 0)` и
   `setClipRect`/`setOpacity` убраны: полоса рисуется прямо в теле функции. Вид в стиле сикбара:
   `Antialiasing` включён, незаполненная часть — `QColor{255,255,255,60}`, заполненная — `accent`
   (`m_theme->compactAccent()` из 4а), закругление радиусом `v.height()/2`, круглая ручка радиусом
   `m.seekbarKnob * 0.8 / 2` тем же акцентом (при перетаскивании `accent.lighter(130)`) с тёмной
   подложкой `QColor{0,0,0,90}` на 1 px больше, как у ручки сикбара.
2. **`metrics()`, компактная ветка.** Высота полосы стала `m.seekbarH` (4 px, как у сикбара) вместо
   `scale(12)`; ширина ограничена снизу `scale(60)`: было `clamp(..., 0.0, scale(100))`, стало
   `clamp(..., scale(60), scale(100))`. `volX` считается как раньше — сразу за кнопкой громкости,
   то есть полоса начинается правее всего ряда кнопок и на узком окне на кнопки не налезает.
3. **Значок динамика стал декоративным в компактном режиме:** в `triggerButton` ветка `Btn::Volume`
   при `compact()` сразу делает `break` (клик ничего не делает, `m_showVolumeBar` не переключается);
   в `drawCompactButton` добавлен флаг `decorativeVolume`, который отключает и подсветку при
   наведении, и осветление значка. В обычном режиме клик по динамику работает как раньше.
4. **Интерактивность:** в `mouseMoveEvent` (курсор), `mousePressEvent` (начало перетаскивания) и
   `wheelEvent` (колесо) условие `m_showVolumeBar && inVolumeBar(pos)` заменено на
   `(compact() || m_showVolumeBar) && inVolumeBar(pos)`. То есть в компактном режиме полоса ловит
   клик/перетаскивание/колесо без требования «открытости», а в обычном режиме — только после
   открытия кнопкой. Сами обработчики (`setVolumeFromX`, `Btn::Volume` в колесе) не менялись.

**Проверка include (обязательная по `TASKS_4.md`).** Новых типов 4б не вводит: `QColor`
(`#include <QColor>` уже есть, добавлен в 4а), `QPainter`/`QPointF`/`QRectF` (`<QPainter>`),
`std::floor`/`std::clamp`/`std::max` (`<algorithm>`, `<cmath>` уже есть), `Settings::Core::OutputVolume`
(`<core/coresettings.h>` уже есть), `GeorgiaTheme` (`"georgiatheme.h"` уже есть). Ничего не добавлено,
потому что всё уже подключено; `lowerbarwidget.h` не менялся.

**Локально не собрано** (правило 2). Commit и Push — за человеком
(сообщение: «Phase 4b: always-visible volume slider»).

**Что НЕ проверено.**
- Компиляция и линковка 4а+4б на GitHub ещё не запускались.
- Не проверено визуально: не налезает ли полоса на кнопки на самом узком окне; видна ли ручка при
  громкости 0 (ручка рисуется на левом краю полосы) и при 100% (на правом краю); совпадает ли
  высота 4 px с сикбаром после масштабирования Windows 125%/150%.
- Ширина 60 px — минимум; на окне уже примерно 560 px логической ширины полоса всё равно может
  выйти за правый край, это ограничение задания, а не проверенный результат.

### Задача 4в: единый фон без швов (сделано, локально не собрано)

Причина шва была ровно та, что описана в задании: `LyricsWidget` строил **собственный** размытый фон
(`updateBlurredCover` → `m_blurred`) и растягивал его по своей панели с затемнением `QColor{0,0,0,115}`,
а верхняя панель, обложка и нижняя панель рисовали полосы **общего** `Backdrop` с затемнением
`0,0,0,150`. Разные изображения (разный кроп при растяжении) и разная яркость — отсюда видимая граница
сверху и снизу от текста песен.

Правки только в `src/lyricswidget.cpp` (13 добавленных строк, 2 изменённых). `.h` не менялся,
`m_blurred` и `updateBlurredCover()` оставлены как есть — они нужны для некомпактного режима.

1. **Подключён `Backdrop`** (`#include "backdropwidget.h"`). Раньше файл его не знал: тип приходил
   только косвенно через `georgiatheme.h`, где `Backdrop` — forward-объявление (для `Backdrop*` этого
   хватало, но не для вызова `paint`). Это ровно тот класс ошибки, на котором дважды упала сборка
   (`QJsonObject` в `lowerbarwidget.cpp`), поэтому include добавлен явно.
2. **`paintModern`: в компактном режиме фон — общий `Backdrop`.** Развилка:
   `if(compact) m_theme->backdrop()->paint(p, this);` — панель рисует свою полосу того же
   общеоконного изображения, что верхняя панель, обложка и нижняя панель. Иначе поведение прежнее:
   `m_blurred` (некомпактный режим) либо сплошная заливка палитры. Собственное затемнение `0,0,0,115`
   в компактном режиме не накладывается — затемнение теперь одно на всех, внутри `Backdrop`
   (`BackdropDim = 150` в `backdropwidget.cpp`). Отдельного слоя поверх панели не добавлено.
3. **Цвет текста.** Условие выбора белого было `!m_blurred.isNull()`; теперь
   `const bool overBackdrop = !m_blurred.isNull() || compact;`. В компактном режиме `m_blurred` может
   быть пустым (он не пересчитывается, если панель нулевого размера), и без этой добавки текст стал бы
   тёмным на тёмном фоне.
4. **Подписка на `Backdrop::changed`** в конструкторе, сразу после подписки на `coverChanged`:
   `QObject::connect(m_theme->backdrop(), &Backdrop::changed, this, qOverload<>(&QWidget::update));` —
   точно так же, как в `TopMenuWidget` (там строка 109) и `ArtworkWidget` (41). Без неё кроссфейд
   350 мс шёл бы мимо панели текстов, и она отставала бы на кадр.
5. **Пункт 4 задания (убрать линии и тени на стыках) проверен, новых правок не потребовал.**
   В `lowerbarwidget.cpp` градиент `PANEL BOTTOM SHADOW` лежит **после** `if(m.compact) { ...; return; }`
   (строки 342–347), то есть в компактном режиме до него управление не доходит. В `mainpanelwidget.cpp`
   `paintEvent` нет вовсе — только у вспомогательного `FadeOverlay`. В `artworkwidget.cpp` оба
   градиента (`ALBUM ART SHADOWS`, `PANEL MIDDLE SHADOW`) уже обёрнуты в `!isCompact`, а верхнюю панель
   агент исправил в прошлой сессии (`if(!compact)` вокруг `PANEL TOP SHADOW`). Единственный источник
   границы оставался в `lyricswidget.cpp` — он и устранён.
6. **Пункт 5 задания (пересчёт координат) проверен: `Backdrop::paint` уже корректен.**
   `paintBand` берёт `widget->mapTo(window, QPoint{0,0})` и строит прямоугольник
   `{-origin.x(), -origin.y(), windowSize}`, рисуя в координатах виджета. `LyricsWidget` лежит внутри
   `MainPanelWidget` со смещением на высоту верхней панели (40 px), поэтому без этого сдвига полоса
   была бы сдвинута вниз. Пересчёт есть, править нечего. Заодно это значит, что стык верхней панели
   и панели текстов теперь совпадает попиксельно, а не только по яркости.

**Проверка include (обязательная по `TASKS_4.md`).** Классы, использованные в правленом файле как
полный тип: `Backdrop` — добавлен `#include "backdropwidget.h"` (см. пункт 1);
`QColor` — добавлен явный `#include <QColor>` (строка 10), хотя он и раньше приходил транзитивно через
`<QPainter>`; в файле `QColor` используется как полный тип в 15 местах, включая новую строку 803;
`GeorgiaTheme` — `#include "georgiatheme.h"` уже был; `QPainter` — `<QPainter>` уже был;
`QWidget` (`QWidget::update`) — приходит через `lyricswidget.h` (`#include <QWidget>`);
`qOverload` — из `<QtGlobal>`, приходит через любой Qt-заголовок. Ничего больше не добавлено.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Phase 4c: unified backdrop for lyrics»).

**Что НЕ проверено.**
- Компиляция и линковка 4а+4б+4в на GitHub не запускались ни разу. В частности не проверено, что
  `qOverload<>(&QWidget::update)` в этом контексте разрешается так же, как в `TopMenuWidget`.
- Визуально не проверено главное: исчез ли шов на самом деле. Проверить можно только скриншотом
  страницы Lyrics на границе с верхней панелью и с нижней панелью.
- Не проверено, достаточно ли затемнения `150` для читаемости текста песен: в некомпактном режиме
  тексты затемнялись на `115`, в компактном теперь `150`. Если текст покажется слишком бледным,
  править надо **только** `BackdropDim` в `backdropwidget.cpp` (задание, пункт 3), а не добавлять слой
  на панель.
- Не проверено, нет ли расхождения по вертикали из-за того, что `LyricsWidget` в компактном режиме
  занимает не всю панель, а `m_artRect` обложки: фон общий, но панель текстов может быть уже/уже
  позиционирована иначе, чем панель обложки.

### Задача 4г: остальные разделы в стиле Lyrics (сделано, локально не собрано)

Новый файл `src/glassstyle.h` — пространство имён `Fooyin::Georgia::Glass` с семью inline-функциями
цвета из таблицы задания: `text()` `{245,247,250}`, `secondaryText()` `{168,180,196}`,
`mutedText()` `{120,132,148}`, `line()` `{255,255,255,40}`, `hover()` `{255,255,255,22}`,
`scrollbar()` `{255,255,255,70}`, `rowAccent(accent)` (акцент с альфой 60). Заголовок добавлен в
`SOURCES` в `CMakeLists.txt` (рядом с `georgiatheme.h`) — это единственная правка сборки.

Общее для всех четырёх разделов: развилка по `m_theme->compactMode()`; в компактном режиме фон —
`m_theme->backdrop()->paint(p, this)` (та же полоса общего размытого изображения, что у верхней
панели, обложки, нижней панели и Lyrics), цвета — из `glassstyle.h`, в некомпактном режиме ни одна
строка старого поведения не изменена. В каждом конструкторе добавлена подписка на
`Backdrop::changed` (кроссфейд 350 мс) и на `compactModeChanged`.

1. **Library** (`librarywidget.cpp`). `paintEvent`: `fillRect(rect(), bg)` заменён на общий `Backdrop`;
   подчёркивание поиска, текст «Nothing found», полоса прокрутки — цвета из таблицы.
   `paintGrid` и список строк: `nowPlayingBg` → `Glass::rowAccent(accent)`, `sideMarker` → акцент,
   рамки выделения/наведения → `Glass::line()`, при наведении добавлена заливка `Glass::hover()`,
   текст → `Glass::text()` / `Glass::secondaryText()`, счётчики → `Glass::mutedText()`,
   `rowStripes` в компактном режиме отключены. Поле поиска: в компактном режиме `QPalette::Base`
   прозрачный, текст `Glass::text()`, подсказка `Glass::secondaryText()`. Логика раскраски вынесена
   в лямбду `applySearchPalette` и вызывается из конструктора, по `paletteChanged` и по
   `compactModeChanged`.
2. **Biography** (`biographywidget.cpp`). `p.fillRect(rect(), pal.p(u"bg"_s))` → общий `Backdrop`;
   статус, заголовок артиста, линия под ним, текст биографии (`QTextDocument` + `PaintContext`) и
   подпись «Source: Wikipedia» — цвета из таблицы.
3. **Details** (`detailswidget.cpp`). В `renderStatic` фон `pal.g(u"bg"_s)` → общий `Backdrop`,
   а `detailsBg` (сплошная подложка) и тень диска в компактном режиме **не рисуются** (иначе
   перекрыли бы фон). Текст: значения `Glass::text()`, подписи-ключи `Glass::secondaryText()`,
   `Rating` — акцент. Логотипы кодеков/каналов: `lightBg` теперь `false` в компактном режиме, то
   есть берутся белые варианты (`...-white.png`), а не чёрные. Подписки идут на
   `invalidateStatic`, потому что весь статический слой кэшируется в `QPixmap`.
4. **Library Explorer** (`explorerwidget.cpp`). `p.fillRect(rect(), m_col.bg)` → общий `Backdrop`.
   В `updateColours()` после обычного расчёта добавлен блок: в компактном режиме `m_col`
   переопределяется целиком (`bg`/`closeBg` → `Glass::hover()`, `line` → `Glass::line()`,
   `text`/`textHovered` → `Glass::text()`, `rowPlayingBg` → `Glass::rowAccent(accent)`,
   `sideMarker` → акцент). Это и убирает красную заливку: она бралась из primary-цвета обложки.
   Полоса прокрутки → `Glass::scrollbar()`, заглушки «нет обложки» → `Glass::mutedText()`.

**Проверка include (обязательная по `TASKS_4.md`).** Классы, использованные в правленых файлах как
полный тип, и их заголовки:
- `Backdrop` (вызов `paint`) — добавлен `#include "backdropwidget.h"` во все четыре файла. Раньше тип
  был известен только forward-объявлением через `georgiatheme.h`, чего для вызова метода **не
  достаточно** — это ровно тот класс ошибки, на котором дважды упала сборка (`QJsonObject`).
- `Glass` — добавлен `#include "glassstyle.h"` во все четыре файла (новый заголовок).
- `GeorgiaTheme` (`compactMode()`, `compactAccent()`, `backdrop()`) — `#include "georgiatheme.h"` был.
- `QColor` — добавлен явный `#include <QColor>` во все четыре файла (в `librarywidget.cpp` и
  `explorerwidget.cpp` его не было; в `biographywidget.cpp`/`detailswidget.cpp` тоже добавлен).
- `QPalette` — добавлен явный `#include <QPalette>` в `librarywidget.cpp` (там `QPalette::Base/Text/
  PlaceholderText`) и в `biographywidget.cpp` (`QPalette::Text`). Раньше приходил транзитивно.
- `QPainter` — `<QPainter>` был во всех четырёх.
- `QWidget::update` в `qOverload<>(&QWidget::update)` — `QWidget` приходит через `*.h`
  (`fywidget.h`/`QWidget`); `qOverload` — из `<QtGlobal>`.
- `Palette` — через `georgiatheme.h` → `colorengine.h`, как и раньше.
Ничего не добавлено в `*.h`: заголовки не менялись.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Phase 4d: glass style for library, biography, details and explorer»).

**Что НЕ проверено.**
- Компиляция и линковка 4а+4б+4в+4г на GitHub не запускались ни разу.
- Визуально не проверено главное: исчезли ли сплошные заливки у Library, Biography, Details и
  Library Explorer; читается ли светлый текст на светлых обложках; нет ли швов на переходах между
  страницами.
- Не проверено, достаточно ли затемнения `150` из `Backdrop` для мелкого текста Details (кегль
  `hdQhd4k(17,18,18)`): при необходимости править только `BackdropDim` в `backdropwidget.cpp`.
- Не проверено, не конфликтует ли прозрачный `QPalette::Base` поиска с `WA_OpaquePaintEvent`
  у `LibraryWidget`.
- `MainPanelWidget::styleLibrary()` объявлена и определена, но **не вызывается ниоткуда** (мёртвый
  код порта): она бы задала тёмную палитру и `QLineEdit` со сплошным фоном. Не трогалась — по
  правилу «минимальные правки»; если палитра поиска когда-нибудь начнёт перебиваться, смотреть надо
  туда.

### Задача 4г: что было до правки (для отката)

`librarywidget.cpp`: `paintEvent` начинался с `const QColor bg = pal.l(u"bg"_s, pal.p(u"bg"_s)); p.fillRect(rect(), bg);`; в `paintGrid` и в списке строк везде брались `pal.l(...)`; в конструкторе была одна подписка на `paletteChanged` с inline-телом (без `applySearchPalette`); `#include "backdropwidget.h"`, `"glassstyle.h"`, `<QColor>`, `<QPalette>` отсутствовали.
`biographywidget.cpp`: `p.fillRect(rect(), pal.p(u"bg"_s))` и все цвета текста из `pal.p(...)`; `#include "backdropwidget.h"`, `"glassstyle.h"`, `<QColor>`, `<QPalette>` отсутствовали.
`detailswidget.cpp`: `renderStatic` заливал `pal.g(u"bg"_s)` и `pal.g(u"detailsBg"_s)` всегда; `lightBg` считался без проверки компактного режима; `#include "backdropwidget.h"`, `"glassstyle.h"`, `<QColor>` отсутствовали.
`explorerwidget.cpp`: `paintEvent` заливал `m_col.bg`; блока переопределения `m_col` не было; `#include "backdropwidget.h"`, `"glassstyle.h"`, `<QColor>` отсутствовали.
Откат = вернуть эти строки, удалить подписки на `Backdrop::changed`/`compactModeChanged` и удалить `src/glassstyle.h` (вместе со строкой в `CMakeLists.txt`).

### Задача 4в: что было до правки (для отката)

`paintModern` начинался так: `const Palette& pal = m_theme->palette();` затем
`if(!m_blurred.isNull()) { p.drawPixmap(0, 0, m_blurred); } else { p.fillRect(...); }`, и ниже
`const QColor base = !m_blurred.isNull() ? QColor{255, 255, 255} : pal.p(u"row_title_normal"_s);`.
Подписки на `Backdrop::changed` в конструкторе не было; `#include "backdropwidget.h"` и
`#include <QColor>` отсутствовали. Откат = вернуть эти строки и удалить подписку.

### Задача 4б: что было до правки (для отката)

`paintCompact`: блок `if(m_volumeReveal > 0) { ... }` с `setClipRect`, `setOpacity`, тёмным
прямоугольником `QColor{0,0,0,120}` и заполнением высотой `v.height() - scale(4)`.
`metrics()`: `const double volH = m_theme->scale(12);` и
`const double volW = std::clamp(ww - volX - m.edgeMargin, 0.0, m_theme->scale(100));`.
`drawCompactButton`: без флага `decorativeVolume`.
`triggerButton`, `mouseMoveEvent`, `mousePressEvent`, `wheelEvent`: условие `m_showVolumeBar && inVolumeBar(pos)`.

### Задача 4а: что было до правки (для отката)

В компактных функциях `paintCompact` и `drawCompactButton` акцент брался из палитры напрямую:
`const QColor accent = pal.g(u"progressBarFill"_s, QColor{120, 190, 240});`, а полоса громкости —
`pal.g(u"volumeBarFill"_s, QColor{120, 190, 240})`. Значок play/pause был `QColor{16, 24, 32}`,
остальные значки `QColor{236, 240, 245}`, при наведении `QColor{255, 255, 255}`; заполненная часть
сикбара была `QColor{255, 255, 255, 210}`, ручка при перетаскивании — `QColor{255, 255, 255}`.
Откат = вернуть эти строки и удалить два метода из `georgiatheme`.

### Задача 5а: белый акцент для серых обложек (сделано, локально не собрано)

Правки в трёх файлах, ничего кроме цветов не тронуто.

1. **`georgiatheme.cpp`, `compactAccent()`:** запасной цвет `QColor{160, 210, 245}` → `QColor{255, 255, 255}`.
   Это единственное место с таким фолбэком: он возвращается и когда у обложки нет пригодного тона
   (`h < 0 || s < 0.28`), и когда обложки нет вообще (через `palette().g(key, fallback)`). Комментарий
   над функцией поправлен (было «light blue»).
2. **`georgiatheme.h`:** комментарий к `compactAccent()` — «a light blue» → «white». Только комментарий.
3. **`lowerbarwidget.cpp`, анонимное пространство имён:** добавлена функция `accentHover(c, pressed)`
   ровно по тексту задания (`lightnessF() > 0.9` → `darker(140/118)`, иначе `lighter(130/115)`), и все
   шесть мест, где для наведения/нажатия вызывался `accent.lighter(...)`, переведены на неё:
   ручка сикбара при перетаскивании (было `lighter(130)`), ручка громкости при перетаскивании
   (`lighter(130)`), заливка круга play/pause при нажатии (`lighter(115)`) и наведении (`lighter(108)`),
   значок кнопок при нажатии (`lighter(130)`) и наведении (`lighter(115)`).
   Ни одного `accent.lighter(...)` в файле не осталось — только внутри самой `accentHover`.
4. `GeorgiaTheme::onAccent()` не менялся: для белого он и так возвращает `QColor{16, 24, 32}`.

**Проверка include (обязательная по `TASKS_5.md`).** Правленые файлы:
- `georgiatheme.cpp` — `QColor` (создание `QColor{255,255,255}`, `QColor::fromHslF`, `getHslF`):
  `#include <QColor>` есть (строка 11). Новых типов не добавлено.
- `georgiatheme.h` — `QColor` в возвращаемом типе: `#include <QColor>` есть (строка 8).
- `lowerbarwidget.cpp` — `QColor` в сигнатуре и теле `accentHover`: `#include <QColor>` есть (строка 11).
  `accentHover` вызывается только на объектах `QColor`. Других новых типов нет.
Правка в `.h` — только комментарий, поэтому ничего не ломает.

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2), ни на GitHub.
- Визуально не проверено: как выглядит белая кнопка play/pause с тёмным значком на серой обложке;
  заметно ли `darker(118)` при наведении (это ослабление на ~7%, специально мягкое — по тексту задания).
- Порог `lightnessF() > 0.9` взят из задания, на реальных обложках не подбирался. Цвета обложек,
  у которых акцент попадает в диапазон `0.9 < lightnessF() <= 1.0` но не белый, теперь тоже затемняются
  при наведении, а не осветляются — это ожидаемо и соответствует заданию.

### Задача 5в: всегда открываться в компактном размере (сделано, локально не собрано)

Правки только в `src/georgiaplugin.cpp`. `Georgia/CompactWindowApplied` больше не читается и не
пишется нигде (проверено поиском по `src/`), сам ключ в `fooyin.conf` не удаляется — как и просило
задание.

1. **Новые константы** вместо `CompactWidth/CompactHeight` (930 x 1150): `CompactWindowWidth = 720`,
   `CompactWindowHeight = 960`, `CompactMinWidth = 480`, `CompactMinHeight = 640`,
   `CompactWindowMargin = 40`.
2. **Новый класс `CompactWindowFilter`** в анонимном пространстве имён, рядом с `RoundedCornersFilter`.
   Ставится фильтром событий на главное окно (как и `RoundedCornersFilter`, но без `#ifdef Q_OS_WIN`).
   - На **первом** `QEvent::Show` окна (флаг `m_applied`) вызывает `applyCompactSize()` через
     `QTimer::singleShot(0, ...)`: fooyin восстанавливает сохранённую геометрию в момент показа,
     поэтому размер выставляется уже после неё, когда управление вернётся в цикл событий.
     Дальнейшие показы в этом сеансе размер не трогают — размер, выставленный человеком руками,
     сохраняется до закрытия плеера.
   - `applyCompactSize()`: если окно развёрнуто/во весь экран/свёрнуто — `showNormal()`; размер
     720 x 960; если доступная высота экрана меньше `960 + 40`, то `height = 92% доступной`,
     `width = 3/4 height` (пропорция 3:4); минимальный размер окна — 480 x 640, но не больше
     фактически применённого (иначе на очень низком экране минимум вытолкнул бы окно за экран);
     затем окно сдвигается внутрь `availableGeometry()`, если восстановленная позиция выходила за
     край. Позиция при этом не «переставляется» без нужды — сдвиг только на величину выхода.
3. **Подписка на `compactModeChanged`** в конструкторе фильтра: включение компактного режима на лету
   применяет размер и минимум, выключение — снимает минимум (`setMinimumSize(0, 0)`), чтобы старая
   широкая раскладка снова могла сжиматься.
4. **Фильтр ставится при `georgiaActive`** (раскладка Georgia активна), а не только при включённом
   компактном режиме: иначе пункт «Compact mode» в `Options` не смог бы применить размер. Сам размер
   при этом применяется только если компактный режим включён.
5. Класс обращается к `GeorgiaTheme` из анонимного пространства имён (глобальная область), поэтому
   тип всюду записан полностью: `Fooyin::Georgia::GeorgiaTheme`.

**Проверка include (обязательная по `TASKS_5.md`).** Классы, использованные в правленом файле как
полный тип, и их заголовки:
- `QObject` (базовый класс, `QObject::connect`, `QObject::eventFilter`) — добавлен `#include <QObject>`.
- `QWidget` (`installEventFilter`, `screen`, `isMinimized/isFullScreen/isMaximized`, `showNormal`,
  `setMinimumSize`, `resize`, `frameGeometry`, `move`) — добавлен `#include <QWidget>`.
- `QRect` (`availableGeometry()`, `frameGeometry()`, `.right()/.bottom()/.left()/.top()`) — добавлен
  `#include <QRect>`.
- `QSize` (`setMinimumSize(QSize)`) — добавлен `#include <QSize>`.
- `QScreen` (`window->screen()`, `availableGeometry()`) — добавлен `#include <QScreen>`.
- `QGuiApplication` (`primaryScreen()`) — добавлен `#include <QGuiApplication>`.
- `QTimer::singleShot` — `#include <QTimer>` уже был.
- `QEvent` (`QEvent::Show`) — `#include <QEvent>` уже был.
- `QMainWindow`, `QApplication`, `QWidget` в старом коде — `QMainWindow`/`QApplication` были.
- `GeorgiaTheme` (`compactMode()`, сигнал `compactModeChanged`) — `"georgiatheme.h"` уже был;
  в анонимном пространстве имя записано полностью.
- `std::min`, `std::max` — `#include <algorithm>` уже был; `std::floor`, `std::round` — `#include <cmath>`
  уже был.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Phase 5a+5v: white accent, compact window size on every start»).

**Что НЕ проверено.**
- Компиляция и линковка 5а+5в на GitHub не запускались.
- Не проверено главное: реально ли fooyin восстанавливает геометрию **до** `QEvent::Show` (тогда
  `singleShot(0)` её перекроет) или **после** (тогда окно может мигнуть широким и сжаться). Если
  размер не применится, сдвиг `singleShot(0)` на `singleShot(50)` — первое, что надо попробовать.
- Не проверено, не конфликтует ли `setMinimumSize` с сохранением геометрии самим fooyin при закрытии
  (возможен вариант, когда fooyin сохранит уже компактный размер, но это безвредно: на следующем
  запуске размер всё равно выставляется заново).
- Не проверено поведение на экране ниже 1000 px по высоте: пропорциональное уменьшение (92%) и
  минимум 480 x 640 написаны по заданию, но на реальном экране не проверялись.
- Не проверено, срабатывает ли переключение «Compact mode» в `Options` на лету: подписка на
  `compactModeChanged` есть, но `setCompactMode()` эмитит сигнал только при реальном изменении значения.
- Визуально не проверено, не «прыгает» ли окно при сдвиге внутрь экрана на многомониторной системе
  (`window->screen()` для окна, которое ещё не показано, может вернуть не тот экран).

### СБОРКА 5г+5д: ЧЕТЫРЕ C2065 `'m': undeclared identifier` (исправлено)

**Причина — моя ошибка, а не проблема API.** В четырёх местах я написал `if(m.compact)`, где `m` —
это префикс полей класса (`m_theme`, `m_seeking`), а не объект метрик. `Metrics m` объявляется
локально только там, где он реально нужен: в `metrics()` (строка 252, это и есть объявление),
`layoutButtons()`, `paintEvent()`, `inSeekbar()`, `inVolumeBar()`, `seekTo()`, `setVolumeFromX()`,
`mousePressEvent()`. В `mouseMoveEvent`, `mouseReleaseEvent` и `leaveEvent` метрик **нет** — я вставил
туда guard по аналогии с `paintEvent`, не проверив область видимости. Компилятор нашёл ровно это:

```
src/lowerbarwidget.cpp(1113): error C2065: 'm': undeclared identifier
src/lowerbarwidget.cpp(1180): error C2065: 'm': undeclared identifier
src/lowerbarwidget.cpp(1188): error C2065: 'm': undeclared identifier
src/lowerbarwidget.cpp(1234): error C2065: 'm': undeclared identifier
```

**Исправление (минимальное, ровно четыре строки).** Все четыре `if(m.compact)` заменены на
`if(compact())` — то есть на тот же вызов, которым в этих же функциях уже проверяется компактный
режим (строка 1124 в `mouseMoveEvent`, 1142 в `mousePressEvent`, 1214 в `wheelEvent`, 1081 в
`triggerButton`). `compact()` возвращает `m_theme->compactMode()`, а `Metrics::compact` — это просто
его копия, записанная в начале `metrics()`, поэтому замена тождественна и ничего не меняет по
смыслу. Общую функцию выбрал именно поэтому: она уже есть, вызывается из нескольких мест и не
требует ни копировать расчёт метрик, ни заводить в обработчиках лишнюю переменную `Metrics`.

| Строка | Функция | Было | Стало |
|---|---|---|---|
| 1113 | `mouseMoveEvent` | `if(m.compact)` | `if(compact())` |
| 1180 | `mouseReleaseEvent` (ветка `m_seeking`) | `if(m.compact)` | `if(compact())` |
| 1188 | `mouseReleaseEvent` (ветка `m_volumeDrag`) | `if(m.compact)` | `if(compact())` |
| 1234 | `leaveEvent` | `if(m.compact)` | `if(compact())` |

**Сплошная проверка остальных `m.` (пункт 4 задания).** Пройден весь файл: 88 использований `m.` в
одиннадцати функциях. Все они находятся в функциях, где `Metrics m` определён:
`metrics()` (35), `paintEvent()` (15), `paintCompact()` (13 — там `m` приходит **параметром**
`const Metrics& m`), `layoutButtons()` (9), `inSeekbar()` (3), `inVolumeBar()` (3), `seekTo()` (2),
`compactKnobRadius()` (1), `compactSliderThickness()` (1 — тоже параметр), `setVolumeFromX()` (1),
`mousePressEvent()` (1). Других мест, где `m.` использовался бы без определения, **не осталось**:
единственные пять оставшихся `m.compact` (строки 258, 382, 435, 996, 1013) лежат в `metrics()`,
`layoutButtons()`, `paintEvent()`, `inSeekbar()`, `inVolumeBar()` — во всех пяти `m` объявлен.

Логика 5г и 5д не тронута, другие файлы не менялись (в этой правке изменён только
`src/lowerbarwidget.cpp`). Локально не собиралось (правило 2).

**Что НЕ проверено.** Перезапуск сборки на GitHub: исправление не проверено компилятором. Ошибок
других типов в прошлом логе не было, поэтому ожидается зелёная сборка, но это ожидание, а не факт.

### Задачи 5г и 5д: нижняя панель (сделано, локально не собрано)

Обе задачи сделаны в одной сессии (как рекомендует `TASKS_5.md`) и касаются только компактной
панели. Файлы: `src/lowerbarwidget.h`, `src/lowerbarwidget.cpp`, плюс одна зависимая правка в
`src/georgiaplugin.cpp` (высота панели в раскладке). Некомпактная раскладка не тронута: её ветка в
`metrics()`/`paintEvent` осталась дословно как была, все новые поля `Metrics` заполняются только в
компактной ветке.

**Вертикальная раскладка — ровно 186 px, без пустоты (5г).** Панель собирается снизу вверх, и
высота `CompactHeight` подобрана так, чтобы блоки и зазоры заполняли её точно:
`14 (сверху) + 28 (название) + 22 (артист) + 0 (зазор) + 64 (кнопки) + 16 + 24 (строка времени) +
18 (снизу) = 186`. Зазор между артистом и кнопками — это остаток высоты, зажатый в `0..20`
(`CompactMaxGap`): при 186 он равен нулю, то есть пустоты нет вообще, а на случай панели другой
высоты зазор не даёт блоку уехать вверх. Раньше название/артист рисовались по метрикам шрифта
(`titleFm.height()`), теперь у каждой строки фиксированный бокс (`CompactTitleH`/`CompactArtistH`) —
иначе сумма не сходилась бы. Высота выросла 170 → 186 (**+16 px**, верхняя граница задания;
уменьшить нельзя: 64 px кнопки + 30 px текста + 24 px времени + 48 px отступов = 166, то есть при
170 зазор был бы отрицательным и блок налез бы на кнопки). Лишняя высота уходит обложке.

**Кнопки (5г).** Play/pause — круг 64 px (было 38), значок внутри `0.42 * 64`. Остальные
(режим, назад, вперёд, динамик) — глиф 30 px в области нажатия 48 x 48, все центрированы на одной
линии с кругом. Расстояние между центрами соседних кнопок 88, в узком окне уменьшается до 64.
Ряд — четыре кнопки (shuffle, prev, play/pause, next), **кнопка Volume из `CompactButtons` убрана**:
она больше не часть центрированного ряда, а голова группы громкости у правого края, поэтому
рисуется отдельным вызовом `drawCompactButton` и получает свою область нажатия `m.volumeGlyph`.
Группа громкости прижата к правому краю с отступом 28 (значок, затем ползунок).

**Ладдер на узком окне (5г).** В `metrics()` есть цикл (до 24 попыток): пока группа громкости
пересекается с рядом кнопок (зазор меньше 12 px), по порядку уменьшается шаг до 64, потом ширина
ползунка до 80, потом убирается значок динамика, и только в крайнем случае ползунок продолжает
сжиматься. Порядок ровно как в задании, ползунок и кнопки не налезают никогда. Проверено
арифметикой (не компилятором): 1000 px — шаг 88, ползунок 130, значок есть, зазор 116;
720 — шаг 64, ползунок 130, значок есть, зазор 12; 480 — шаг 64, ползунок 70, значка нет, зазор 14.

**Полосы (5д).** Сикбар и ползунок громкости: толщина 6 (было 4), закруглённые концы, ручка видна
всегда, радиус 6. При наведении на полосу (область ±12 px от центральной линии, по горизонтали
расширена на радиус ручки) ручка растёт до 9, полоса до 8; при перетаскивании радиус 10. Анимация
120 мс (`QVariantAnimation` на каждый ползунок, `OutCubic`), состояние сбрасывается в `leaveEvent`.
`setMouseTracking(true)` уже был в конструкторе. Ползунок громкости: ширина 130 (было до 100), в
узком окне уменьшается по правилам 5г. Цвета не менялись (заполненная часть и ручка — акцент,
незаполненная — `QColor{255,255,255,60}`). Ручка громкости больше не «меньше сикбаровой»: у неё тот
же радиус, как просит задание.

**Версия раскладки (правка в `georgiaplugin.cpp`, обязательная).** `CompactHeight` изменился, а
высота панели едет в сохранённый `Georgia.fyl` (в `splitterState`). Старая проверка искала в файле
только **имя** ключа `CompactLayout`, поэтому у человека с уже сохранённой раскладкой осталась бы
старая высота 170 и панель была бы обрезана. Теперь `LowerBarWidget::CompactLayoutVersion` = **2**,
а `georgiaplugin.cpp` находит ключ, читает идущее за ним число и удаляет `Georgia.fyl`, если оно не
равно текущей версии (поиск с `indexOf` + `toInt`, без опоры на пробелы в JSON). Ручного удаления
файла человеком по-прежнему не требуется.

**Проверка include (обязательная по `TASKS_5.md`).** Классы, использованные как полный тип, и их
заголовки в правленых файлах:
- `QVariantAnimation` — в `.h` уже был `#include <QVariantAnimation>`; в `.cpp` приходит через `.h`.
- `QVariant` (`QVariant::toDouble()`) — добавлен `#include <QVariant>` в `.cpp`.
- `QEasingCurve` (`QEasingCurve::OutCubic`) — добавлен `#include <QEasingCurve>` в `.cpp` (в файле
  использовался и раньше для `m_volumeAnim`, но явного include не было).
- `QFontMetricsF` (`{timeFont}`, `elidedText`) — добавлен `#include <QFontMetricsF>`.
- `QRectF` (поля `Metrics`, создание объектов) — добавлен `#include <QRectF>` в `.cpp` **и** в `.h`
  (в `.h` он был нужен и раньше для полей `Button::rect`/`volumeBar`).
- `QPointF` (`p.drawEllipse(QPointF{...})`) — добавлен `#include <QPointF>`.
- `QColor` — `#include <QColor>` был (добавлен в 4а).
- `QFont` (`QFont timeFont = ...`) — добавлен `#include <QFont>` (приходил транзитивно).
- `QPen`, `QImage`, `QLinearGradient` — использовались в старом коде; добавлены `#include <QPen>`,
  `#include <QImage>` (первый нужен для `QPen{...}`, второй — для `std::vector<QImage> flags`).
- `QPainter`, `QMouseEvent`, `QTimer`, `QTimerEvent`, `QJsonObject` — уже были.
- `std::clamp`, `std::max`, `std::min` — `#include <algorithm>` был; `std::round`, `std::floor` —
  `#include <cmath>` был.
- `GeorgiaTheme`, `Backdrop`, `Palette`, `Track`, `PlayerController`, `Settings::Core::OutputVolume`
  — соответствующие заголовки (`georgiatheme.h`, `backdropwidget.h`, `core/track.h`,
  `core/player/playercontroller.h`, `core/coresettings.h`, `utils/settings/settingsmanager.h`) уже были.
- `QByteArray` в `georgiaplugin.cpp` (`QFile::readAll()`, `indexOf`) — добавлен
  `#include <QByteArray>`.
Новых типов fooyin не вводилось, API не выдумывался: использованы только `QVariantAnimation`,
`QRectF`, `QPainter` и существующие методы `m_theme`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Phase 5g+5d: bigger compact buttons, thicker sliders»).

**Что НЕ проверено.**
- Компиляция и линковка 5г+5д на GitHub не запускались. В частности не проверено, что
  `std::array<Btn, 4>` и цикл `for(const Btn btn : CompactButtons)` с ручным счётчиком `i`
  компилируются так, как задумано (арифметика проверена только на бумаге).
- Визуально не проверено главное: действительно ли исчезла пустота между артистом и кнопками, не
  стали ли кнопки слишком крупными, читается ли глиф 30 px в области 48 px.
- Не проверено, не задевает ли увеличенный круг play/pause (64 px, плюс тёмная обводка +2 px)
  строку времени при масштабировании Windows 125%/150%: все размеры идут через `m_theme->scale()`,
  но на реальном экране это не смотрелось.
- Не проверено, что `Georgia.fyl` действительно перезапишется: логика удаления написана по формату
  JSON fooyin, но сам файл у человека не читался (в песочнице его нет). Если высота панели после
  сборки останется старой, первое, что надо проверить — что удалился `Georgia.fyl`.
- Не проверено, что рост ручки при наведении виден: `mouseMoveEvent` вызывает `update()` через
  анимацию, но панель имеет `Qt::WA_OpaquePaintEvent`, и на живом окне это не смотрелось.
- Порог зазора 12 px между кнопками и ползунком и шаги ладдера (8 и 10 px) взяты из задания
  «по смыслу», на реальных ширинах окна не подбирались.

### Задачи 5г и 5д: что было до правки (для отката)

`lowerbarwidget.h`: `CompactHeight = 170`; константы `CompactMargin/CompactTitleTop/CompactButtonGap`;
`std::array<Btn, 5> CompactButtons{PlaybackOrder, Prev, PlayPause, Next, Volume}`; в `Metrics` не было
`btnStep`, `volumeGlyph`, `volumeGlyphShown`; не было `startBarHover`, `compactKnobRadius`,
`compactSliderThickness` и шести полей hover-состояния; `CompactLayoutVersion = 1`.
`lowerbarwidget.cpp`: `m.seekbarH = scale(4)`, `m.seekbarKnob = scale(7)`, `m.btnSize = scale(38)`,
`m.btnSpacing = scale(18)`; `m.seekbarY = wh - edgeMargin - (knob/2 + h/2)`;
`m.btnY = seekbarY - scale(CompactButtonGap) - btnSize`; `m.titleY = scale(CompactTitleTop)`;
ползунок громкости считался от конца ряда кнопок (`clamp(ww - volX - edgeMargin, scale(60), scale(100))`);
название/артист рисовались по `titleFm.height()`; полосы рисовались высотой `m.seekbarH` без ручки
переменного радиуса; в `inVolumeBar` компактной ветки не было; в `mouseMoveEvent`/`mousePressEvent`/
`mouseReleaseEvent`/`leaveEvent` не было вызовов `startBarHover`.
`georgiaplugin.cpp`: проверка `preCompact = !content.contains(LowerBarWidget::CompactLayoutKey)`.
Откат = вернуть эти строки и удалить новые include/поля/методы; `CompactLayoutVersion` вернуть в 1.

### Задача 5е: раздел Details в компактном виде (сделано, локально не собрано)

Правки только в `src/detailswidget.cpp` и `src/detailswidget.h`. При выключенном компактном режиме
не изменена ни одна строка старого поведения: компактная ветка добавляется ранним `return`/`if`, а
`gridRows()` получает флаг `compact` и только подменяет подписи и форматы значений.

1. **`detailswidget.h` — новый `struct CompactLayout`** (внутри класса, в `private`, рядом с
   `GridRow`): `art`, `disc`, `album`, `artist`, `accentBar`, `heading`, `card` (`QRectF`),
   `rowHeight`, `rows` (сколько строк влезло) и пять `QFont` (album/artist/heading/key/value).
   Шрифты лежат в структуре, чтобы `compactLayout()` считал геометрию и рисование одними и теми же
   метриками. Добавлены объявления `renderCompact(QPainter&, const CompactLayout&)` и
   `compactLayout() const`; `artRect()` не менялся (его использует `MainPanelWidget::placeLyrics`).
2. **`updateArt()`** — ранний `return` в компактном режиме: `m_artRect` берётся из
   `compactLayout().art` (квадрат, ~33% ширины, не выше 36% высоты), обложка масштабируется в этот
   квадрат. Широкая ветка (0.75 ширины, смещение 0.66) осталась дословно как была.
3. **`updateDiscArt()`** — в компактном режиме `m_discRect` берётся из `compactLayout().disc`:
   диск того же диаметра, что обложка, сдвинут вправо так, что выступает на треть диаметра.
   `discSize` для рендера диска теперь берётся из `m_discRect.width()` (раньше — из высоты
   обложки, что в компактном режиме дало бы неверный размер). Тень диска (`m_discShadow`) считается
   как раньше и в компактном режиме рисуется в `renderCompact`.
4. **`gridRows()`** — учёт компактного режима: подписи `Rel. Date` → `Release date`,
   `Playing List` → `Playing list` (остальные как есть, без прописных); даты `Added`/`Last Played`
   без возраста в скобках (`compactDate`, только `ГГГГ-ММ-ДД`); `Rel. Date` — только первые 10
   символов; номер трека `10 / 13` (с пробелами); логотипы кодека, каналов и флаг страны в
   компактном режиме не подставляются — везде текст. Строка `Data` (`940 kbps · 14.0 MB`) уже была
   в таком виде, менять не потребовалось. Порядок строк сохранён.
5. **`compactLayout()`** — вся вертикальная раскладка: поля по 10% `W` с каждой стороны; шапка
   (обложка + диск, название прописными ~38 px с уменьшением шрифта при длинном названии, артист
   прописными ~26 px приглушённым цветом, акцентная полоска 92x5 скруглённая); заголовок
   `ALBUM INFORMATION` с `QFont::AbsoluteSpacing 2`; карточка со строками высотой 42 (сжимаются до
   30), строки берутся из `gridRows()` — сколько помещается, столько и рисуется. Всё содержимое
   центрируется по высоте виджета равными отступами сверху и снизу.
6. **`renderCompact()`** — фон рисует `m_theme->backdrop()->paint(p, this)` (как в 4г), затем тень
   диска, название/артист/акцентная полоска, заголовок, карточка (`QColor{255,255,255,14}` +
   рамка `QColor{255,255,255,30}`, радиус 16) и строки: подпись приглушённым `Glass::mutedText()`,
   значение `Glass::text()` (кроме `Rating` — акцент), разделители `QColor{255,255,255,25}` с
   отступом 20 по краям. Колонка значений начинается на 42% ширины карточки. `drawTimeline` в
   компактном режиме не вызывается (в `renderStatic` до него управление не доходит).
7. **`paintEvent`** — обложка в компактном режиме рисуется со скруглением 14 px
   (`QPainterPath::addRoundedRect` + `setClipPath`), диск вращается как раньше (`m_discAngle`).
   Проверка «диск не выше обложки» для компактного режима ослаблена намеренно: там диск шире
   обложки, и старое условие отбросило бы его.
8. **Подписка на `compactModeChanged`** в конструкторе теперь вызывает `updateArt()`, а не только
   `invalidateStatic()`: прямоугольники обложки и диска зависят от режима. Вторая подписка
   (`Backdrop::changed` → `invalidateStatic`) не менялась.

**Проверка include (обязательная по `TASKS_5.md`).** Классы, использованные в правленых файлах как
полный тип, и их заголовки:
- `detailswidget.h`: добавлены `#include <QFont>` (`QFont` в полях `CompactLayout`), `<QImage>`
  (поле `m_discSource` — был подключён транзитивно), `<QPoint>` (`m_shadowOffset`), `<QRect>`
  (`m_artRect`, `m_discRect`), `<QRectF>` (`CompactLayout`), `<QString>` (`GridRow`), `<vector>`
  (`std::vector<GridRow>`). Всё это используется в объявлениях, то есть как полный тип.
- `detailswidget.cpp`: добавлены `#include <QDate>` (`QDate::fromString/currentDate`),
  `<QFont>` (`QFont::AbsoluteSpacing`, локальные `QFont`), `<QFontMetricsF>` (`QFontMetricsF` —
  раньше приходил через `<QPainter>`), `<QHash>` (таблицы подписей и кодеков), `<QImage>`,
  `<QPen>` (`QPen{...}`), `<QPointF>` (`QPointF{...}`), `<QRect>`, `<QRectF>`, `<QSize>`,
  `<QStringList>`, `<algorithm>` (`std::clamp`/`std::min`/`std::max`), `<cmath>` (`std::floor`,
  `std::round`, `std::fmod`), `<vector>` (`std::vector`).
- `QPainterPath` (скругление обложки) — `#include <QPainterPath>` уже был.
- `QColor`, `QDateTime`, `QDir`, `QFile`, `QFileInfo`, `QJsonDocument`, `QJsonObject`,
  `QTextLayout`, `QPainter`, `QMouseEvent`, `QWheelEvent`, `QScreen`, `QTimerEvent` — уже были.
- `Backdrop` (`backdrop()->paint`) — `#include "backdropwidget.h"` уже был (добавлен в 4г).
- `Glass` (`Glass::text/secondaryText/mutedText`) — `#include "glassstyle.h"` уже был (4г).
- `GeorgiaTheme` (`compactMode()`, `compactAccent()`, `backdrop()`) — `#include "georgiatheme.h"` был.
- `Track` (`album()`, `artists()`, `effectiveAlbumArtist()`, `trackNumber()`, `addedTime()` и т.д.) —
  `#include <core/track.h>` был; все использованные методы уже встречаются в этом же файле или в
  других файлах проекта (`effectiveAlbumArtist` — в `librarywidget.cpp`, `playlistwidget.cpp`,
  `lyricswidget.cpp`). Новых имён API не выдумано.
- `Palette` — через `georgiatheme.h` → `colorengine.h`, как и раньше.
Новых полей класса не добавлено, поэтому размер `DetailsWidget` не изменился.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Phase 5e: compact Details page»).

**Что НЕ проверено.**
- Компиляция и линковка 5е на GitHub не запускались. В частности компилятором не проверено, что
  `struct CompactLayout` с `QFont`-полями, возвращаемый по значению из `compactLayout() const`,
  и `[[nodiscard]]` на нём компилируются так, как задумано (проверено только чтением).
- Визуально не проверено главное: похожа ли страница на `docs/details-ref.jpg`. Сам файл
  `docs/details-ref.jpg` в песочнице **отсутствует** (в репозитории есть только
  `docs/screenshots/{main,library,details}.jpg`), поэтому макет собран по текстовому описанию из
  задания, а не по картинке. Если у человека есть `details-ref.jpg`, сверить надо в первую очередь
  пропорции шапки и высоту карточки.
- Не проверено, помещаются ли строки карточки на ширинах 480/720/1000: арифметика посчитана, но на
  живом окне не смотрелась. При 480 px логической ширины колонка значений получается узкой
  (карточка 384 px, значения ~180 px), поэтому длинные значения обрезаются многоточием — это
  заложено в код (`QFontMetricsF::elidedText`), но не проверено, что обрезка выглядит прилично.
- Не проверено, что шрифт названия уменьшается до читаемого: цикл уменьшает кегль от 38 до 24 с
  шагом 1, но подбор на реальных длинных названиях не проверялся.
- Не проверено, вращается ли диск в новом положении (проверка «диск не выше обложки» для
  компактного режима ослаблена) и не выходит ли он за правый край: диск выступает на треть
  диаметра, а текстовая колонка начинается сразу за ним.
- Не проверено, не конфликтует ли `placeLyrics()` с новым `artRect()`: в компактном режиме
  `m_artRect` теперь квадрат 33% ширины, а не «левая половина», поэтому тексты песен поверх Details
  могут лечь в другой прямоугольник, чем раньше.
- Не проверено, перерисовывается ли страница при переключении компактного режима на лету
  (`setCompactMode()` эмитит `compactModeChanged` только при реальном изменении значения).

### Задача 5е: что было до правки (для отката)

`detailswidget.h`: не было `struct CompactLayout`, `renderCompact()`, `compactLayout()`; не было
include `<QFont>`, `<QImage>`, `<QPoint>`, `<QRect>`, `<QRectF>`, `<QString>`, `<vector>`.
`detailswidget.cpp`: не было include `<QDate>`, `<QFont>`, `<QFontMetricsF>`, `<QHash>`, `<QImage>`,
`<QPen>`, `<QPointF>`, `<QRect>`, `<QRectF>`, `<QSize>`, `<QStringList>`, `<algorithm>`, `<cmath>`,
`<vector>`; не было функций `compactDate`, `compactLabel`, `elideLines`; `updateArt()` считал
обложку только по широкой формуле; `updateDiscArt()` объявлял `const int discSize` в начале и
`m_discRect` всегда по формуле `amount = 0.455`; `gridRows()` не знал про компактный режим
(подписи, даты с возрастом, `10/13` без пробелов, логотипы кодека/каналов и флаг страны всегда);
`renderStatic` в компактном режиме только заливал `Backdrop`; `paintEvent` рисовал обложку без
скругления и проверял `m_discRect.height() <= m_artRect.height()`; подписка на `compactModeChanged`
вызывала `invalidateStatic`. Откат = вернуть эти строки и удалить перечисленные include/структуры/
методы.

### Задача 6а: центровка кнопок, курсор динамика, кривая громкости (сделано, локально не собрано)

Файлы: `src/lowerbarwidget.cpp` (все правки) и `src/lowerbarwidget.h` (без изменений — всё
уложилось в существующие поля `Metrics::btnStep`, `volumeGlyph`, `volumeGlyphShown` и константы).
Некомпактная раскладка не тронута: все правки лежат либо в компактной ветке `metrics()`, либо в
`layoutButtons()` после `if(m.compact)`, а в обычном режиме кривая громкости применена только к
ползунку, который и так отдельный элемент.

1. **Центровка.** `layoutButtons()`, компактная ветка: раньше ряд считался как блок
   `rowW = btnSize + step * (shown - 1)` с левым краем `(width() - rowW) / 2`, то есть центрировался
   **весь ряд целиком** (высота 5г довела это до съезда влево — задача ставит Play/Pause в центр).
   Теперь центр кнопки Play/Pause — ровно `width() / 2`: `cx = centre + m.btnStep * (i - playIndex)`,
   где `playIndex` — позиция `Btn::PlayPause` в `CompactButtons` (ищется по массиву, а не зашита
   числом). Остальные кнопки получают те же `m.btnStep`, что и раньше, и стоят симметрично.
   В `metrics()` тот же `playIndex` и лямбда `rowHalfW(step)` дают правый край ряда для ладдера:
   `rowR = ww / 2 + btnSize / 2 + step * (shown - 1 - playIndex)`. Ряд с центром в `width() / 2`
   имеет справа меньше места, чем ряд, центрированный целиком (там правый край был
   `ww/2 + (btnSize + step * (shown - 1)) / 2`), поэтому ладдер срабатывает раньше: шаг уменьшается
   примерно с 700 px, ползунок — примерно с 655 px. Группа громкости по-прежнему прижата к правому
   краю и на центр ряда не влияет — это и было требование.
2. **Курсор над динамиком.** В компактном режиме значок динамика декоративный (клик ничего не
   делает, это сделано в 4б), но `mouseMoveEvent` давал над ним `Qt::PointingHandCursor`, потому что
   `buttonAt(pos) == Btn::Volume` попадает в общее условие `hovered >= 0`. Добавлено
   `overDecorativeVolume = (hovered == Btn::Volume && compact())`, и общее условие `clickable`
   начинается с `!overDecorativeVolume`. Над ползунком громкости (`inVolumeBar`) курсор остаётся
   «рукой», в обычной раскладке значок динамика — по-прежнему настоящая кнопка с «рукой».
3. **Кривая громкости.** Две функции в анонимном пространстве имён, рядом с `accentHover`:
   `sliderToVolume(pos) = pos * pos * pos` и `volumeToSlider(volume) = std::cbrt(volume)`. Кубическая,
   а не квадратичная: настройка `Settings::Core::OutputVolume` — это амплитудный множитель, а
   громкость воспринимается логарифмически, поэтому именно куб даёт на середине ползунка примерно
   −18 dB (комфортный уровень), а на правом краю — максимум. Квадрат давал бы на середине −12 dB,
   то есть заметно громче комфортного. Применение:
   - `setVolumeFromX()` — позиция ползунка переводится `sliderToVolume(pos)` перед записью;
   - `wheelEvent()` — колесо двигает позицию (`volumeToSlider(v) + steps * 0.02`), затем переводит
     обратно `sliderToVolume(...)`; шаг колеса 2% теперь одинаково ощущается на любом уровне;
   - отрисовка ручки и заливки — обе ветки (`paintCompact` и старая полоса `paintEvent`) считают
     `fillW` по `volumeToSlider(volume)`, иначе ручка стояла бы не там, где её отпустили.
   «Ручка не прыгает»: обратная функция применяется при каждом чтении настройки, поэтому внешнее
   изменение громкости (другое приложение, fooyin) ставит ручку на ту же позицию, которую дал бы
   клик по этому месту ползунка.

**Проверка include (обязательная).** Новых типов задача не вводит:
- `std::clamp`, `std::max`, `std::min` — `#include <algorithm>` уже есть (строка 27 после правки).
- `std::cbrt` — `#include <cmath>` уже есть (строка 28).
- `double`, `int`, `QColor`, `QRectF`, `QPointF`, `QFontMetricsF` — используются только в телах уже
  подключённых заголовков; `QColor` (`<QColor>`), `QRectF` (`<QRectF>`), `QPointF` (`<QPointF>`),
  `QFontMetricsF` (`<QFontMetricsF>`) все подключены явно, с задач 5г/5д.
- `Btn`, `CompactButtons`, `Metrics` — свои типы из `lowerbarwidget.h`.
- `Qt::ArrowCursor`, `Qt::PointingHandCursor` — enum `Qt`, приходит через `<QtGlobal>` из любого
  Qt-заголовка; в файле уже используется в этом же месте.
- `Settings::Core::OutputVolume` — `<core/coresettings.h>` уже есть.
Новых `#include` не потребовалось; `.h` не менялся, поэтому список include там не проверялся заново.

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что `std::cbrt` на MSVC виден из `<cmath>` в этой
  конфигурации (`_USE_MATH_DEFINES` не нужен: `cbrt` не константа, но это ожидание, а не факт).
- Визуально не проверено главное: смотрит ли теперь кнопка Play/Pause ровно в центр (по скриншоту
  `1.jpg` съезд был заметный, арифметика проверена только на бумаге); не стал ли ряд шире, чем
  позволяла прежняя центровка, и не срабатывает ли ладдер на обычной ширине 720–930 px.
- Не проверено, попадает ли `playIndex` в 2 при любом порядке `CompactButtons`: он ищется по
  массиву, поэтому порядок можно менять, но сама арифметика на живом окне не смотрелась.
- Не проверено, не «выключается» ли рука над динамиком вместе с подсветкой: подсветку гасит
  `decorativeVolume` в `drawCompactButton`, курсор — новая проверка в `mouseMoveEvent`, это два
  разных места, и согласованность видна только на экране.
- Кривая `pos³` подобрана по описанию пожелания («около 50% — комфортно»), на реальных треках
  человека не измерялась. Если 50% покажется тихим, менять надо только степень в двух функциях.

### Задача 6а: что было до правки (для отката)

`lowerbarwidget.cpp`: не было функций `sliderToVolume`/`volumeToSlider` в анонимном пространстве имён;
`layoutButtons()` в компактной ветке центрировал **весь ряд**:
`rowW = m.btnSize + m.btnStep * (shown - 1)`, `rowL = (width() - rowW) * 0.5`,
`cx = rowL + m.btnSize / 2 + m.btnStep * i`;
в `metrics()` правый край ряда для ладдера был `rowR = (ww + m.btnSize + step * (shown - 1)) * 0.5`;
`const double fillW = std::ceil(v.width() * volume);` в `paintEvent`;
`const double fillW2 = std::floor(v.width() * volume);` в `paintCompact`;
`setVolumeFromX` писал `v` напрямую; колесо писало `std::clamp(v + steps * 0.02, 0.0, 1.0)`;
`mouseMoveEvent` не знал про декоративный динамик (`clickable = hovered >= 0 || ...`).
Откат = вернуть эти строки и удалить две функции. `lowerbarwidget.h` и `STATUS.md` в правке 6а
не меняли ничего, кроме этих записей.

### Задача 6г: тень обложки и пять строк в `ALBUM INFORMATION` (сделано, локально не собрано)

Правки только в `src/detailswidget.cpp`; `detailswidget.h` **не менялся** — ни новых полей, ни новых
методов не потребовалось. Некомпактный режим не тронут: обе правки лежат внутри ветки
`if(compact)` / под условием `if(compact)`, а широкая ветка `gridRows()` получает те же строки,
что и раньше, в том же порядке.

1. **Мягкая тень вокруг обложки.** В `paintEvent`, в компактной ветке, **перед** отрисовкой
   скруглённой обложки рисуются 6 слоёв скруглённого прямоугольника: каждый следующий слой больше
   предыдущего (`grow = scale(8) * i / 6`), с уменьшающейся прозрачностью
   (`alpha = 40 * (6 - i + 1) / 6`, то есть от 40 до ~7) и общим смещением вниз `scale(3)`.
   Радиус скругления растёт вместе со слоем (`radius + grow`), поэтому тень повторяет форму
   обложки и не даёт углов. Слои рисуются **после** диска, поэтому тень ложится и на диск тоже —
   обложка аккуратно отделяется и от диска, и от размытого фона. Тень рисуется в `paintEvent`
   (а не в `renderStatic`), потому что обложка рисуется каждый кадр поверх кэша `m_static`, и
   тень обязана лежать ровно под ней. `p.setPen(Qt::NoPen)` перед циклом, чтобы слои не давали
   контуров; `Antialiasing` уже включён строкой выше.
   **Почему не альфа-блюр:** рядом в файле есть `blurAlpha()` (для тени диска), но она строит
   `QImage` размером с диск и трижды проходит по нему box-blur'ом — на каждый кадр вращения диска
   это лишняя работа. Шесть `drawRoundedRect` дешевле и дают ту же «мягкую» кромку.
2. **Только пять строк в `ALBUM INFORMATION`.** В `gridRows()` в конце добавлен фильтр: при
   `compact` возвращается новый вектор ровно из строк `Year`, `Track`, `Genre`, `Codec`, `Data`
   **в этом порядке** (порядок задаёт статический вектор `wanted`, а не исходный порядок строк).
   Реализация — `std::find_if` по уже собранному `rows` для каждой из пяти подписей, поэтому
   пустое значение по-прежнему просто не попадает в список: строка не выводится, а не показывается
   прочерком (это текущая логика `add()` — она пропускает пустые значения, и она сохранена).
   Остальные строки (`Channels`, `Source`, `Added`, `Last Played`, `Play Count`, `Rating`, `Mood`,
   `Playing list`, `Disc`, `Edition`, `Label`, `Catalog` и т.д.) в компактном режиме отбрасываются.
3. **`Year` вместо `Rel. Date` в компактном режиме.** В фильтр попадает подпись `Year`, но полная
   дата релиза (`2004-05-11`) раньше давала строку `Rel. Date`, а не `Year`, — тогда строка `Year`
   просто пропала бы, и в карточке осталось бы четыре строки. Поэтому ветка даты разделена: при
   `compact` полная дата сокращается до года (`date.left(4)`) и выводится подписью `Year`; при
   выключенном компактном режиме остаётся прежняя строка `Rel. Date` с полной датой и возрастом в
   скобках. Год из четырёх цифр (`date.size() == 4`) и раньше давал `Year` и не изменился.
   `compactDate`/`compactLabel` не тронуты; `Rel. Date` → `Release date` из `compactLabel` теперь
   в компактном режиме недостижимо (строка отфильтрована), но функция оставлена как есть.

**Проверка include (обязательная).** Правка не вводит ни одного нового типа — только уже
использованные в этом же файле. Проверено по строкам 1–38:
- `std::find_if` — `<algorithm>` (строка 36) уже подключён явно (там же `std::clamp`/`std::min`/`std::max`).
- `std::vector`, `std::vector<GridRow>` — `<vector>` (строка 38) уже подключён; `GridRow` — свой тип
  из `detailswidget.h`.
- `std::round` (в расчёте альфы) — `<cmath>` (строка 37) уже подключён.
- `QRectF` (объект `art`), `QRectF::adjusted` — `<QRectF>` (строка 26) уже подключён; в файле
  `QRectF` используется и раньше (строки 109, 532, 554, 736…).
- `QColor` (слои тени) — `<QColor>` (строка 10) уже подключён.
- `QPainterPath`, `QPainter::drawRoundedRect`, `QPainter::setBrush`, `Qt::NoPen` — `<QPainterPath>`
  (строка 22) и `<QPainter>` (строка 34) уже подключены; `drawRoundedRect` и `Qt::NoPen` уже
  используются в `renderCompact` (строки 970, 981).
- `QString` (вектор `wanted`) — `<QString>` через `detailswidget.h` (строка 13) и `<QStringList>`
  (строка 28); в файле `QString` используется повсеместно.
- `m_theme->scale()` — объявлен в `georgiatheme.h` (строка 124), `#include "georgiatheme.h"` есть (4).
- **Новых include не добавлено, потому что все нужные уже были.** `detailswidget.h` не менялся, поэтому
  его список include не пересматривался.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6g: cover shadow and five ALBUM INFORMATION rows»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что `std::find_if` с лямбдой `[&wantedLabel]` и
  `static const std::vector<QString>` внутри функции компилируются так, как задумано (прочитано, но
  не собрано). `static` локальная переменная в функции-члене `const` безопасна: инициализация
  потокобезопасна (C++11 magic statics), содержимое не меняется.
- **Визуально не проверено главное — тень.** Числа подобраны по описанию: размах `scale(8)`,
  смещение `scale(3)`, пиковая прозрачность 40, 6 слоёв. Не проверено, не выглядит ли тень
  «полосатой» (у ступенчатых слоёв бывают видимые кольца) и не слишком ли она тёмная/светлая на
  светлых обложках. Если полосы видны, первое, что менять — число слоёв (больше) и `ShadowPeak`
  (меньше); если тень слабая — `ShadowPeak` и `blur`.
- Не проверено, не выходит ли тень за пределы виджета слева/сверху: обложка стоит на `margin = 10%`
  ширины, а размах тени `scale(8)` — при 480 px логической ширины это 48 px против 8 px тени, запас
  большой, но на живом окне не смотрелось. Тень не обрезается: у виджета нет `setClipRect` в этом
  месте, но `Qt::WA_OpaquePaintEvent` означает, что тень вне `m_artRect` ложится на уже
  нарисованный фон (это и нужно).
- Не проверено, что после фильтра в карточке ровно **пять** строк на всех треках: если у трека нет,
  например, `Genre` или `Codec`, строк будет меньше (пустые значения пропускаются по текущей логике
  `add()`). Задание это допускает («пропусти строку»), но конкретное поведение на реальных файлах
  человека не смотрелось.
- Не проверено, как выглядит `Year` = `2004` вместо `Rel. Date` = `2004-05-11` — по заданию строка
  должна называться `Year`, поэтому дата сокращена до года; если человек хочет полную дату под
  подписью `Year`, менять надо только `date.left(4)` на `date.left(10)`.
- Не проверено, что диск не перекрывает тень неудачно: тень рисуется поверх диска (диск рисуется
  раньше), то есть на стыке обложки и диска видна тёмная полоса тени. Задумано так, но на экране
  не смотрелось.
- `renderStatic` в компактном режиме вызывает `renderCompact`, который берёт `gridRows()` повторно —
  теперь это отфильтрованные пять строк, поэтому высота карточки в `compactLayout()` и число
  нарисованных строк согласованы автоматически (обе стороны зовут один и тот же `gridRows()`).
  Это проверено чтением, не сборкой.

### Задача 6г: что было до правки (для отката)

`detailswidget.cpp`, `gridRows()`: ветка полной даты была одна —
`add(u"Rel. Date"_s, compact ? date.left(10) : date + (age.isEmpty() ? QString{} : u" ("_s + age + u")"_s));`
(`QDate d` и `QString age` считались всегда); в конце функции не было блока фильтра, стоял просто
`return rows;`.
`detailswidget.cpp`, `paintEvent`, компактная ветка: после `p.setRenderHint(QPainter::Antialiasing);`
сразу шёл `QPainterPath clip; clip.addRoundedRect(QRectF{m_artRect}, radius, radius);` — цикла слоёв
тени не было.
Откат = вернуть эти строки и удалить блок фильтра и цикл тени (переменные `art`, `blur`, `offset`,
`ShadowLayers`, `ShadowPeak`). `detailswidget.h` в этой правке не менялся.

### Задача 6д: фиксированная шапка в компактном Details (сделано, локально не собрано)

Правка только в `src/detailswidget.cpp` (функция `compactLayout()` плюс её комментарий);
`detailswidget.h` **не менялся** — ни новых полей, ни новых методов. Некомпактный режим не тронут:
вся правка лежит внутри `compactLayout()`, которую зовут только при `compactMode()`.

**Причина сдвига шапки.** В `compactLayout()` вертикальная позиция считалась как
`top = (h - totalH) / 2`, где `totalH = headerH + headingGap + headingH + cardGap + cardH`, а
`cardH = shown * rowHeight` — то есть **фактическая** высота карточки. Поэтому при другом числе
строк (у трека нет `Genre` или `Codec`, или строки не помещаются) менялись и `cardH`, и `totalH`,
и весь блок «центрировался» заново: шапка с обложкой, диском, названием, исполнителем и акцентной
полоской уезжала вверх или вниз. Это ровно то, что просил исправить человек.

**Что сделано (минимально).** Центрирование теперь считается не по фактической карточке, а по
**эталонной**: `cardRefH = CardRowsMax * rowMax` (5 строк по 42), `totalRefH = headerH + headingGap +
headingH + cardGap + cardRefH`, `top = max(0, (h - totalRefH) / 2)`. `CardRowsMax = 5` — это
существующее ограничение `gridRows()` (в компактном режиме карточка отдаёт ровно `Year, Track,
Genre, Codec, Data`), поэтому эталон совпадает с полной карточкой и ничего не «съезжает».
`top` больше не зависит ни от `shown`, ни от `rowHeight`, ни от `cardH`, поэтому шапка стоит на
одном и том же месте при любом числе строк.

**Второе требование (карточка растёт только вниз).** Свободное место под карточку теперь считается
от фиксированного `top`: `room = h - top - headerH - headingGap - headingH - cardGap - scale(8)`
(раньше из `h` вычитались те же слагаемые, но без `top`, то есть позиция шапки в расчёт не входила).
Дальше логика не менялась: строки 42 px сжимаются к 30, лишние отбрасываются, `cardH = shown *
rowHeight`. Заголовок `ALBUM INFORMATION` (`l.heading`) и карточка (`l.card`) по-прежнему привязаны к
`top` фиксированными зазорами `headingGap` и `cardGap`, поэтому они стоят ниже шапки на неизменном
расстоянии, а карточка при росте числа строк удлиняется вниз, не двигая верхний блок.

**Побочный эффект (осознанный).** Раньше при меньшем числе строк страница выглядела «плотнее по
центру»; теперь у короткой карточки снизу остаётся больше пустого места — это цена фиксированной
шапки, и это соответствует требованию. При нехватке высоты `room` уменьшается, и первым сжимается
`rowHeight` (до 30), затем отбрасываются строки; `top` при этом не меняется, пока `totalRefH <= h`.

**Проверка include (обязательная).** Правка не вводит ни одного нового типа:
- `CardRowsMax` — локальная `constexpr int`, ничего не требует.
- `double`, `std::max` — `<algorithm>` (строка 36) уже подключён; `m_theme->scale()` — `georgiatheme.h`.
- `QRectF` (`l.art`, `l.card`, `l.heading`) — `<QRectF>` (строка 26) уже подключён.
- `QFont`/`QFontMetricsF` (`albumFm`, `headingFm`) — `<QFont>` (16) и `<QFontMetricsF>` (17) уже есть.
- `std::floor` — `<cmath>` (37) уже есть; `std::min`/`std::max` — `<algorithm>`.
- `gridRows()` — объявлена в `detailswidget.h` (82); `CompactLayout` — свой тип оттуда же.
- **Новых include не добавлено, потому что все нужные уже были.** `detailswidget.h` не менялся,
  поэтому его список include не пересматривался; в нём по-прежнему `<QBasicTimer>`, `<QElapsedTimer>`,
  `<QFont>`, `<QImage>`, `<QPixmap>`, `<QPoint>`, `<QRect>`, `<QRectF>`, `<QString>`, `<vector>` —
  все используются как полный тип в объявлениях.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6d: fixed header in compact Details»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что `constexpr int CardRowsMax` в середине функции и
  умножение `CardRowsMax * rowMax` (`int * double`) компилируются так, как задумано (прочитано,
  но не собрано).
- Визуально не проверено главное — что шапка действительно стоит на месте. Арифметика проверена на
  бумаге: при 5 строках и `room` не меньше `5 * rowMax` результат совпадает с прежним поведением
  (`totalRefH == totalH`), то есть на полной карточке страница выглядит как раньше; расхождение
  появляется только при меньшем числе строк, и именно там шапка теперь не двигается.
- Не проверено, не окажется ли карточка при 4 строках визуально «оторванной» от низа страницы:
  пустое место снизу теперь больше, чем раньше (см. побочный эффект). Если человек захочет, чтобы
  пустота делилась сверху и снизу, менять надо только формулу `top` (например, центрировать
  `headerH + ... + cardH` с половинным весом карточки) — но тогда шапка снова начнёт сдвигаться.
- Не проверено поведение на очень низком окне, где `totalRefH > h`: тогда `top` зажимается в 0,
  и вся страница прижата к верху — раньше в этом случае она тоже прижималась к верху, но из-за
  меньшего `totalH` могла уехать иначе. На живом окне не смотрелось.
- `renderCompact()` и `updateArt()`/`updateDiscArt()` берут геометрию из того же `compactLayout()`,
  поэтому обложка и диск следуют за новым `top` автоматически; это проверено чтением, не сборкой.

### Задача 6д: что было до правки (для отката)

`detailswidget.cpp`, `compactLayout()`: не было `constexpr int CardRowsMax` и переменных `cardRefH`,
`totalRefH`; `room` считался как `h - headerH - headingGap - headingH - cardGap - m_theme->scale(8)`;
`top` считался как `std::max(0.0, (h - totalH) / 2.0)`, где
`totalH = headerH + headingGap + headingH + cardGap + cardH` (с фактической `cardH`), и объявлялся
**после** расчёта `shown`/`cardH`. Комментарий над функцией заканчивался словами
«Everything is centred vertically.». Откат = вернуть эти строки (в частности, вернуть `totalH` и
пересчитать `top` от него, снова объявив `top` после `cardH`). `detailswidget.h` в этой правке
не менялся.

### Задача 6б: поиск в Library и перетаскивание ползунка (сделано, локально не собрано)

Файлы: `src/librarywidget.cpp`, `src/librarywidget.h`. Некомпактный режим не тронут по смыслу: все
правки одинаково работают в обоих режимах, но ни одна строка старой раскладки не переписана —
рисование полосы прокрутки вынесено в `drawScrollbar()` (те же цвета, что были), а остальные правки
только добавляют обработчики.

1. **Поиск при открытии раздела — автофокус.** Добавлен `showEvent`: через `QTimer::singleShot(0)`
   поле поиска получает фокус (`m_search->setFocus(Qt::OtherFocusReason)`), когда виджет реально
   показан (`isVisible()`). Раньше фокус оставался у панели/окна, и набранный текст не доходил до
   `QLineEdit`, поэтому фильтрация не срабатывала. Задержка на событийный цикл нужна, потому что
   `MainPanelWidget::updatePanels()` выставляет геометрию уже после показа.
2. **Поиск при печати без фокуса — проброс клавиш.** В `keyPressEvent` перед разбором стрелок:
   любой печатный символ без `Ctrl/Alt/Meta` (`QKeyEvent::text()` + `isPrint()`) переводит фокус в
   поле поиска и проигрывается в него через `QCoreApplication::sendEvent`, поэтому первый же символ
   не теряется. `Backspace`/`Delete` при непустом тексте фильтра тоже уходят в поле, чтобы фильтр
   можно было стереть после клика по списку. Стрелки, `Enter`, горячие клавиши панели не перехватываются.
   Это второй, независимый механизм: если автофокус не сработает, набор всё равно попадёт в поиск,
   когда панель сама в фокусе.
3. **Поле поиска не крадёт стрелки у списка — `eventFilter`.** После автофокуса фокус у поля, поэтому
   `Up`/`Down` перехватываются фильтром и передаются в `keyPressEvent` (листание списка и раскрытие
   узлов работают как раньше), а `Escape` при непустом фильтре очищает его. `Left`/`Right` и весь
   ввод остаются полю, поэтому каретка в тексте двигается как обычно. Без фильтра автофокус сломал бы
   навигацию стрелками.
4. **Ползунок: единая геометрия.** Вынесены `scrollThumbHeight()`, `scrollThumbTop()`,
   `scrollTrack()`, `inScrollbar()`. Рисование и попадание мыши считают одно и то же, поэтому бегунок
   ровно под курсором (раньше попадание вообще не проверялось: `mousePressEvent` работал только по
   строкам и альбомам).
5. **Ползунок: перетаскивание.** В `mousePressEvent` первым делом проверяется `inScrollbar(pos)`:
   нажатие на бегунке запоминает смещение внутри него (`m_scrollbarGrab`) и включает `m_scrollbarDrag`,
   нажатие выше/ниже бегунка центрирует его и сразу перематывает список. `mouseMoveEvent` при
   `m_scrollbarDrag` пересчитывает позицию (`scrollFromPosition` → `scrollToThumbTop` → `setScroll(..., false)`),
   `mouseReleaseEvent` снимает флаг. Прокрутка идёт по пропорции высоты списка: верх полосы = начало,
   низ = `contentHeight() - viewH`. Анимация при перетаскивании отключена, чтобы бегунок не отставал.
6. **Ширина хитбокса.** Бегунок рисуется шириной 6 px (при перетаскивании 8 px), а хватается за
   полосу минимум 16 px у правого края (`scrollTrack()`). Это и была причина «не могу потянуть за
   боковой слайдер»: 6 px мышью не поймать. Бегунок теперь виден, пока курсор в полосе
   (`m_scrollbarHover`), при перетаскивании и во время анимации колеса; курсор над полосой —
   `Qt::PointingHandCursor`. Двойной клик по полосе обрабатывается как нажатие, а не как открытие
   альбома/трека.

**Проверка include (обязательная).** Классы, использованные как полный тип, и их заголовки:
- `QCoreApplication` (`sendEvent`) — добавлен `#include <QCoreApplication>` в `.cpp`.
- `QEvent` (`event->type()`, `QEvent::KeyPress` в `eventFilter`) — добавлен `#include <QEvent>` в `.cpp`.
- `QKeyEvent` (`key->key()`) — `#include <QKeyEvent>` уже был.
- `QMouseEvent` (`event->position()`, `event->button()`) — обработчики использовали его и раньше через
  forward-объявление из `<QWidget>`; добавлен явный `#include <QMouseEvent>`.
- `QShowEvent` (`showEvent`) — добавлен `#include <QShowEvent>` в `.cpp` и forward-объявление
  `class QShowEvent;` в `.h` (в объявлении метода тип используется только по указателю).
- `QPainter` — в `.h` добавлено forward-объявление `class QPainter;` (новый метод `drawScrollbar(QPainter&)`),
  в `.cpp` `<QPainter>` уже был.
- `QRectF` (`scrollTrack()`, `thumb`) — добавлен `#include <QRectF>` в `.h` и в `.cpp`.
- `QPoint` (`inScrollbar(const QPoint&)`, `eventFilter` не нужен) — добавлен `#include <QPoint>` в `.h` и в `.cpp`.
- `QPointF` (`scrollTrack().contains(QPointF{pos})`) — добавлен `#include <QPointF>` в `.cpp`.
- `QObject` (`eventFilter`, `installEventFilter`) — добавлен явный `#include <QObject>` в `.h` плюс
  `#include <QEvent>`; раньше они приходили только через `<QWidget>` в `fywidget.h`.
- `std::clamp`, `std::max`, `std::min`, `std::ranges*`, `std::floor`, `std::round`, `std::function`,
  `std::vector`, `std::unique_ptr` — использовались в файле и раньше; добавлены явные `<algorithm>`,
  `<cmath>`, `<functional>` (приходили транзитивно).
- `QLineEdit`, `QPalette`, `QColor`, `QTimer`, `Glass`, `Palette` — уже были.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6b: library search focus and scrollbar dragging»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
- Не проверено главное для поиска: забирает ли `showEvent` + `singleShot(0)` фокус у окна fooyin на
  самом деле. Если фокус всё равно уходит (например, `FyWidget` ставит свой `focusPolicy`), второй
  механизм — проброс клавиш в `keyPressEvent` — сработает только когда панель сама в фокусе, поэтому
  первым делом надо смотреть, появляется ли курсор в поле поиска при открытии Library.
- Не проверено, не перехватывает ли `eventFilter` у поля поиска нужное самому `QLineEdit`: `Up`/`Down`
  в однострочном поле ничего не делают, так что терять там нечего, но на живом окне это не смотрелось.
  `Left`/`Right` намеренно оставлены полю, чтобы каретка в набранном тексте двигалась.
- Не проверено, не перехватывает ли новый проброс клавиш горячие клавиши fooyin без модификаторов
  (одиночные латинские буквы): раньше они уходили в `FyWidget::keyPressEvent`, теперь — в поиск.
- Не проверено визуально: не налезает ли полоса прокрутки (16 px хитбокс) на текст строки справа;
  бегунок рисуется в тех же 6 px, что и раньше, но правый край сдвинут на 2 px внутрь.
- Не проверено, плавно ли идёт перетаскивание на сетке альбомов: `contentHeight()` для сетки
  считается по `cellHeight()`, и при неполном последнем ряде низ полосы может не совпадать с
  последним пикселем списка (ограничение формулы, не проверено на живых данных).

### Задача 6б-доп: Toggle Mute на иконке динамика (сделано, локально не собрано)

Файлы: `src/lowerbarwidget.cpp`, `src/lowerbarwidget.h`. Правка касается только компактной нижней
панели; в обычной раскладке значок динамика по-прежнему выдвигает ползунок громкости
(`m_showVolumeBar`), это поведение не тронуто.

1. **Иконка снова кликабельная.** Убран флаг `decorativeVolume` из `drawCompactButton` (вместе с ним —
   запрет подсветки и осветления значка), а `mouseMoveEvent` больше не исключает динамик из
   «кликабельных»: над ним снова `Qt::PointingHandCursor`. В `paintEvent` значок получает обычную
   hover-подложку, как остальные кнопки ряда.
2. **Состояние mute — новое поле.** В `.h`: `bool m_muted{false}` и `double m_volumeBeforeMute{0}`.
   Значок громкости в компактном режиме теперь переключает mute через `triggerButton(Btn::Volume)` →
   новый `toggleMute()`.
3. **Что делает клик.** Если звук не выключен (`volume > 0`): позиция ползунка сохраняется
   (`m_volumeBeforeMute = volumeToSlider(volume)`, то есть 0..1 в той же кубической шкале, что и
   ползунок), громкость ставится в 0, `m_muted = true`. Повторный клик возвращает сохранённую
   позицию (`sliderToVolume(...)`), а если сохранённого значения нет — ставит середину ползунка
   (`0.5` как позиция, то есть 12.5% амплитуды по кубической кривой). Клик при уже нулевой громкости
   без сохранённой позиции работает как «включить звук».
4. **Вид при mute.** В `Reborn-Symbols` **нет** кодпойнта выключенного звука: проверено разбором
   `cmap` шрифта `Reborn-Symbols.ttf` из установленного fooyin — есть `U+F026` (Volume) и `U+F028`
   (VolumeUp), а `U+F027` (VolumeDown) отсутствует. Поэтому «иконка выключенного звука» рисуется:
   тот же динамик с прозрачностью 55% плюс диагональная черта акцентом поверх него (`drawLine` с
   `Qt::RoundCap`). Чужой кодпойнт не подставляется: он пришёл бы из системного emoji-шрифта и
   выглядел бы инородно.
5. **Ручное движение ползунка снимает mute.** `m_muted = false` и `m_volumeBeforeMute = 0` в
   `setVolumeFromX()` (перетаскивание и клик по полосе) и в `wheelEvent()`; подписка на
   `Settings::Core::OutputVolume` тоже сбрасывает `m_muted`, если громкость стала больше нуля, —
   так значок не врёт, если громкость поменяли извне.

**Проверка include (обязательная).** Новых типов правка почти не вводит, но проверено всё:
- `QPen` (`QPen slash{...}`, `setWidthF`, `setCapStyle`) — `#include <QPen>` уже был (строка 20).
- `QColor` (`glyphColour`), `QFontMetricsF`, `QPointF` (`drawLine`) — `<QColor>`, `<QFontMetricsF>`,
  `<QPointF>` уже были.
- `Settings::Core::OutputVolume` — `<core/coresettings.h>` уже был.
- `GeorgiaTheme`, `Backdrop`, `Metrics`, `Btn` — свои типы и прежние include.
- `std::max`, `std::clamp` — `<algorithm>` уже был. Иконки — `QString` из анонимного пространства имён.
- Новых `#include` не потребовалось; `.h` получил только два поля и объявление `toggleMute()`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6b extra: volume glyph toggles mute»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
- Не проверено главное: как выглядит перечёркнутый динамик в реальном размере глифа 30 px — длина
  черты взята как `size * 0.30` (около 14 px при области 48 px), на экране не смотрелась.
- Не проверено, что нажатие на динамик не конфликтует с полосой громкости: `buttonAt()` проверяется
  в `mousePressEvent` раньше `inVolumeBar()`, но их прямоугольники рядом, и на узком окне значок
  может исчезнуть по ладдеру (`m.volumeGlyphShown`) — тогда mute с клавиатуры недоступен.
- Не проверено, восстанавливается ли громкость ровно в то же значение: сохраняется позиция ползунка
  (кубический корень), обратно переводится кубом, то есть возможна разница в 1 бит амплитуды.
- Не проверено, не мешает ли новая подписка на `Settings::Core::OutputVolume` (сброс `m_muted`) mute
  на первом же клике: сигнал приходит и после `settings->set(0.0)`, но условие `> 0.0` его не ловит.

### Задача 6в: переход из нижней панели в Library (сделано, локально не собрано)

Файлы: `src/georgiatheme.h/.cpp` (состояние и сигналы), `src/librarywidget.h/.cpp` (раскрытие узлов),
`src/mainpanelwidget.cpp` (связка), `src/lowerbarwidget.h/.cpp` (курсор и клик). Некомпактная
раскладка не тронута: вся новая логика лежит в компактных ветках либо под проверкой
`compactMode()`, а строки старой отрисовки не переписаны — из `paintCompact` только удалены
четыре локальные переменные, которые переехали в `metrics()`.

Человек просил «по нажатию на исполнителя переходить к списку его альбомов в библиотеке, а по
нажатию на трек — к списку треков в альбоме» (`revisions.txt`). Задача в `STATUS.md` называлась
«Переход из Details в библиотеку»; человек уточнил, что имеется в виду **компактная нижняя панель**,
поэтому правки сделаны в `LowerBarWidget`, а не в `detailswidget.cpp`.

1. **`GeorgiaTheme` — два метода и два сигнала.** `showArtistInLibrary(const Track&)` и
   `showAlbumInLibrary(const Track&)` повторяют состояние, которое ставит кнопка `Library`
   (`m_sidePanel = Library`, снимаются `m_detailsShown`, `m_lyricsShown`, `m_playlistShown`), затем
   эмитят `panelChanged()` и, **после него**, новый сигнал `libraryArtistRequested(Track)` /
   `libraryAlbumRequested(Track)`. Порядок важен: `panelChanged` успевает показать и разложить
   библиотеку (`MainPanelWidget::updatePanels`), и только потом приходит запрос на раскрытие.
   В отличие от `toggleSidePanel` методы **не** закрывают панель повторным вызовом: клик по тексту
   всегда приводит в Library. Передаётся `Track`, а не строка имени: имена узлов библиотека строит
   сама (`orUnknown` + `pathFor`), поэтому только она знает, какое именно имя искать.
2. **`LibraryWidget` — публичные `revealArtist(const Track&)` и `revealAlbum(const Track&)`.**
   Никакого нового API не выдумано: используется **существующий** поиск-фильтр (`m_search`) и
   существующее раскрытие узлов (`Node::expanded`, `toggle`, `flatten`, `select`, `setScroll`).
   - `applyRevealFilter(text)` — ставит текст в поле поиска и делает `rebuild()` **синхронно**.
     Таймер поиска (250 мс) для этого стал полем `m_searchTimer` (был локальной переменной) и
     останавливается: иначе его отложенный `rebuild()` выполнился бы после раскрытия, обнулил
     `m_selected` и снял выделение, которое только что поставил переход.
   - `nodeForTrack(track)` — находит лист этого трека обходом `m_root` (сверяя `Track::id()` с
     `m_tracks`, как это делают `containsPlaying` и `buildAlbums`). Индекс трека берётся из полного
     `m_tracks` (`reload()` кладёт туда всю библиотеку), поэтому фильтр его не сдвигает.
   - `expandTo(node)` — выставляет `expanded` у узла и всех родителей и вызывает `flatten()`.
   - `scrollToRow(node)` — доводит список до строки через существующий `setScroll(..., false)`
     (анимацию при переходе не запускаем, чтобы строка была на месте сразу).
   - `revealArtist` — фильтр по **первому** `artists()` (не по склейке `"A, B"`: строка поиска
     ищет подстроку в haystack, а `join` дал бы ложные совпадения). Дальше ищется узел с именем
     артиста (или `effectiveAlbumArtist()`, или `"?"` для пустого тега): сначала точное совпадение,
     потом вхождение подстроки — это покрывает и `Artist`/`Album Artist` (имя = артист), и
     `Album`/`Genre`/`Year`/`Label` (там первый уровень назван иначе). Узел раскрывается, и в
     сетке альбомов список уже отфильтрован по этому исполнителю.
   - `revealAlbum` — фильтр по названию альбома (для трека без тега альбома — по его названию),
     затем раскрывается родитель листа (в любой из семи раскладок родитель листа — это узел
     альбома) и выделяется сам трек через существующий `select()`.
     **Осознанное решение:** сетка альбомов (`m_grid`) не имеет строк треков вообще — это сетка
     альбомов, и клик по ячейке открывает Library Explorer (`emit explorerAlbumRequested`), а не
     список треков. Поэтому при включённой сетке `revealAlbum` **на эту сессию** переключает панель
     в древовидный вид (`m_grid = false`) и уже там раскрывает альбом и выделяет трек. Настройка
     `Georgia/LibraryGrid` при этом **не перезаписывается** (никакого `fileSet`), так что при
     следующем запуске сетка возвращается, и человек может переключить вид обратно вручную.
3. **`MainPanelWidget` — связка.** В конструкторе `m_library` (он хранится как `FyWidget*`)
   приводится через `qobject_cast<LibraryWidget*>` **один раз**, и на него подписываются
   `libraryArtistRequested` → `revealArtist`, `libraryAlbumRequested` → `revealAlbum`. Добавлен
   `#include "librarywidget.h"`: раньше тип в этом файле не был известен вовсе, а для
   `qobject_cast` и взятия адреса метода полное объявление обязательно (тот же класс ошибки, что
   `QJsonObject` в `lowerbarwidget.cpp`). Если раскладка собрана без `GeorgiaLibrary` (`m_library`
   равен `nullptr`), `qobject_cast` вернёт `nullptr` и подписки просто не будет — падения нет.
4. **`LowerBarWidget` — курсор.** В `metrics()` (компактная ветка) добавлены `Metrics::titleRect` и
   `Metrics::artistRect` — те же прямоугольники, что уже считались там для `titleY`/`titleH` и
   `artistH`. `paintCompact` теперь рисует текст в `m.titleRect`/`m.artistRect`, а не в локально
   собранных `QRectF`, поэтому **рисование и попадание мыши считают одну и ту же геометрию**.
   Новый `linkAt(pos)` возвращает `ArtistLink` / `TitleLink` / `NoLink`; он активен только в
   компактном режиме и только когда `isPlaying() && track().isValid()` (иначе строки пустые).
   В `mouseMoveEvent` `linkAt(pos) != NoLink` добавлен в условие `clickable`, поэтому над названием
   и над исполнителем курсор — `Qt::PointingHandCursor`, а не стрелка.
5. **`LowerBarWidget` — клик.** Порядок проверок в `mousePressEvent` не изменён: сначала кнопки,
   потом ползунок громкости, потом сикбар, и только затем ссылки — то есть перетаскивание сикбара
   и ползунка работает как раньше и ссылку не перехватывает. Ссылка запоминается в новом поле
   `m_pressedLink` и открывается в `mouseReleaseEvent` **только если отпускание пришлось на ту же
   строку** — тот же контракт «нажал и отпустил на том же», что у транспортных кнопок. В начале
   `mousePressEvent` `m_pressedLink` сбрасывается, чтобы нажатие, у которого не было отпускания
   (курсор ушёл за пределы виджета), не сработало позже. `openLibraryLink(link)` вызывает
   `m_theme->showArtistInLibrary(track)` либо `showAlbumInLibrary(track)`.

**Проверка include (обязательная).** Классы, использованные как полный тип, и их заголовки:
- `QTimer` в `librarywidget.h` (поле `QTimer* m_searchTimer`) — тип используется только по
  указателю, поэтому достаточно forward-объявления `class QTimer;`; оно добавлено. В `.cpp`
  `#include <QTimer>` уже был (нужен для `new QTimer(this)`, `setSingleShot`, `singleShot`).
- `QStringList` в `librarywidget.cpp` (вектор имён `names`, `<<`) — добавлен явный
  `#include <QStringList>` (раньше приходил транзитивно).
- `LibraryWidget` в `mainpanelwidget.cpp` (`qobject_cast`, `&LibraryWidget::revealArtist`) — добавлен
  `#include "librarywidget.h"`. Это **новый** include в этом файле и обязательный: без полного
  объявления `qobject_cast` к типу не компилируется.
- `GeorgiaTheme` в `mainpanelwidget.cpp` — `#include "georgiatheme.h"` уже был.
- `Track` в `georgiatheme.h` (параметр `const Track&`) — `#include <core/track.h>` уже был (строка 6).
- `Track` в `lowerbarwidget.cpp` (`m_theme->track()`, передача в методы темы) — `#include <core/track.h>`
  уже был (строка 8).
- `QRectF` в `lowerbarwidget.h` (поля `titleRect`/`artistRect` в `Metrics`) — `#include <QRectF>` уже был.
- `QPointF` в `lowerbarwidget.h` (`linkAt(const QPointF&)`) — приходит через `QRectF`/`fywidget.h`;
  в `.cpp` `#include <QPointF>` уже был (им же пользуются `inSeekbar`/`inVolumeBar`).
- `std::function` в `librarywidget.cpp` (обходы `findMatch`/`find`) — `#include <functional>` уже был.
- `std::ranges::find`/`any_of`, `std::max`, `std::clamp` — `#include <algorithm>` уже был.
- `uint8_t` (`enum Link : uint8_t`) — `<cstdint>` приходит транзитивно; так же объявлены `Btn` и
  `View` в этих же файлах, которые компилируются с самого начала.
- **Новых типов fooyin не вводилось, API не выдумывался:** использованы только существующие
  `Track::artists/effectiveAlbumArtist/album/effectiveTitle/id`, `Node::expanded`, `flatten`,
  `select`, `setScroll`, `rebuild` и `QWidget::setCursor`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6v: lower bar links into the Library»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что `qobject_cast<LibraryWidget*>` в `mainpanelwidget.cpp`
  разрешается так, как задумано (`LibraryWidget` наследует `FyWidget` → `QWidget`, `Q_OBJECT` есть),
  и что `enum Link : uint8_t` с полем `m_pressedLink` компилируется.
- **Визуально не проверено главное — сам переход.** Что Library открывается на весь экран в
  компактном режиме — это делает существующий `updatePanels()` (проверено чтением, не сборкой).
  Не проверено, попадает ли фильтр по имени артиста в нужный узел на реальной библиотеке человека:
  если у трека несколько исполнителей, фильтр идёт по первому, а узел может быть назван по
  `effectiveAlbumArtist` — поэтому имён в списке несколько, но подбор на живых тегах не смотрелся.
- Не проверено, что `revealAlbum` при включённой сетке действительно показывает **список треков**:
  для этого код переключает панель в дерево на текущую сессию. Если человек ожидал остаться в сетке
  альбомов (с подсветкой нужного альбома), это ровно то поведение, которое было отвергнуто при
  разработке; вернуть его — заменить блок `if(m_grid) { m_grid = false; ... }` на подсветку ячейки
  `selectAlbum(i)` (арифметика для этого в коде уже есть в предыдущей версии правки).
- Не проверено, что фильтр по названию альбома не отсекает сам трек: строка поиска ищет подстроку в
  haystack `artists + albumArtists + album + title + genres`, поэтому название альбома там есть, но
  на реальных данных (например, альбом с именем из одного символа) это не смотрелось.
- Не проверено, что курсор над названием и исполнителем действительно становится «рукой»: условие
  `linkAt(pos) != NoLink` добавлено в то же место, где раньше решался `clickable`, но на живом окне
  это не смотрелось. Отдельно не проверено, что `linkAt` не срабатывает, когда трек не играет:
  строки тогда пустые, и ссылка не должна подсвечиваться — это проверено чтением кода.
- Не проверено, не мешает ли новая ссылка перетаскиванию сикбара: ссылки проверяются **после**
  `inSeekbar`, а строки текста лежат выше строки сикбара, но на очень низкой панели прямоугольники
  могли бы пересечься. При `CompactHeight = 186` блок текста (14 + 28 + 22) заканчивается на 64 px,
  а сикбар стоит на `wh - 18 - 12 = 156` px — пересечения нет (проверено арифметикой).
- Не проверено, возвращается ли сетка альбомов после перезапуска: `m_grid` читается из
  `Georgia/LibraryGrid` в конструкторе, а `revealAlbum` его не пишет — это проверено чтением.
- Не проверено, не «съедает» ли синхронный `rebuild()` внутри `applyRevealFilter` текст поиска:
  `m_search->setText()` эмитит `textChanged`, таймер стартует и тут же останавливается, а `rebuild()`
  читает текст из поля — гонки нет, но на живом окне не смотрелось.
- Не проверено, что `m_searchTimer` не остаётся остановленным после перехода: следующий набор текста
  снова запускает его через `textChanged`, это проверено чтением.

### Задача 6в: что было до правки (для отката)

`georgiatheme.h`: не было `showArtistInLibrary`/`showAlbumInLibrary`, сигналов
`libraryArtistRequested`/`libraryAlbumRequested`.
`georgiatheme.cpp`: не было их реализаций.
`librarywidget.h`: не было `revealArtist`/`revealAlbum`, `applyRevealFilter`, `nodeForTrack`,
`expandTo`, `scrollToRow`, поля `m_searchTimer`, forward-объявления `class QTimer;`.
`librarywidget.cpp`: таймер поиска был локальной переменной `auto* searchTimer`; не было
`#include <QStringList>` и всех перечисленных методов.
`mainpanelwidget.cpp`: не было `#include "librarywidget.h"` и подписок на `libraryArtistRequested`/
`libraryAlbumRequested`.
`lowerbarwidget.h`: в `Metrics` не было `titleRect`/`artistRect`; не было `enum Link`, `linkAt`,
`openLibraryLink`, поля `m_pressedLink`.
`lowerbarwidget.cpp`: в компактной ветке `metrics()` не считались `textW`/`titleRect`/`artistRect`;
`paintCompact` собирал `QRectF` для текста из локальных `textW`/`titleY`/`titleH`/`artistY`/`artistH`;
`mouseMoveEvent` не знал про ссылки (`clickable = hovered >= 0 || inSeekbar(pos) || ...`);
в `mousePressEvent` не было ветки ссылок и сброса `m_pressedLink`; в `mouseReleaseEvent` не было
блока открытия ссылки.
Откат = вернуть эти строки и удалить перечисленные методы/поля/сигналы/include.

### Правка после 6в: в компактном режиме кнопка Rating убрана из верхней панели

Правки только в `src/topmenuwidget.cpp` и `src/topmenuwidget.h` (+19/−3). Другие разделы не тронуты,
старое поведение сохранено (правило 6): при выключенном компактном режиме кнопка `Rating` остаётся
на месте как раньше.

1. **`topmenuwidget.cpp`, анонимное пространство имён:** добавлена константа `RatingKey{u"Rating"_s}`;
   список панельных кнопок в конструкторе теперь использует её (состав списка не изменился).
2. **Новый приватный метод `panelButtonHidden(const QString& key) const`** (объявлен в `.h` рядом с
   `updatePanelButtons()`) возвращает `m_theme->compactMode() && key == RatingKey`. Это единственное
   место, где решается судьба кнопки, поэтому и раскладка, и попадание курсора смотрят на одно и то же
   условие.
3. **`layoutButtons()`:** кнопка исключена из суммы ширин `total` (`isPanel(btn) && !panelButtonHidden(btn.key)`),
   а в цикле расстановки ей присваивается пустой `QRectF{}` и `continue`, то есть `panelX` для
   остальных кнопок не сдвигается. Так как `total` теперь считается без `Rating`,
   `centredX = std::round((width() - total) / 2)` центрирует ряд `Details, Library, Playlist, Lyrics`
   без пустого зазора справа от `Lyrics` (зазор слева равен зазору справа).
4. **Пустой прямоугольник — это штатный признак «скрыта» в этом виджете:** `paintEvent` пропускает
   кнопки с `rect.isEmpty()`, а `buttonAt()` не может сработать на пустом прямоугольнике. Через
   `buttonAt` идут наведение, клик, правый клик и перетаскивание, поэтому кнопка не рисуется и не
   кликается.
5. **`openMenu()` не тронут:** ветка `btn.key == "Rating"_L1` → `openRatingMenu(...)` осталась на месте,
   как и сам `openRatingMenu()`. `updatePanelButtons()` (Biography → Playlist) тоже не тронут.
6. **Переключение режима на лету** уже обеспечено существующей подпиской в конструкторе: на
   `compactModeChanged` вызываются `updatePanelButtons()` и `update()`, а `layoutButtons()` вызывается
   из каждого `paintEvent`.

**Проверка include (обязательная).** Классы, использованные как полный тип:
- `QString` (`panelButtonHidden(const QString&)`, `key == RatingKey`) — приходит через `topmenuwidget.h`
  → `<gui/fywidget.h>`; в этом же заголовке выше объявлены `QString name() const` / `layoutName()`,
  то есть тип там полный. В `.cpp` `QString` уже использовался в анонимном пространстве имён
  (`const QString Hamburger`). Новый include не нужен.
- `GeorgiaTheme` (`m_theme->compactMode()`) — `#include "georgiatheme.h"` уже был (строка 4).
- `QRectF` (`m_buttons[i].rect = {}`) — поле `Button::rect` и весь `layoutButtons()` уже работают с
  `QRectF` (`QRectF{mx, y, ...}`), тип приходит так же, как раньше. Новый include не нужен.
- `size_t` — уже используется в существующих циклах `for(size_t i{0}; ...)`, приходит через
  `<vector>` из заголовка.
- Новых типов fooyin не вводилось, API не выдумывался: использован только существующий
  `GeorgiaTheme::compactMode()`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Compact mode: hide the Rating button in the top menu»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2), ни на GitHub. В частности
  компилятором не проверено `m_buttons[i].rect = {};`: ожидается value-initialization `QRectF`;
  в этом же файле уже есть такие присваивания (`btn.rect = {};` в блоке обрезки по правому краю).
- Визуально не проверено главное: что ряд из четырёх кнопок стоит по центру и что справа от `Lyrics`
  нет пустого зазора; что на очень узком окне (когда `centredX <= x`) ряд по-прежнему прижат влево,
  как было.
- Не проверено поведение при выключенном компактном режиме: по чтению кода `panelButtonHidden()`
  вернёт `false`, и кнопка `Rating` займёт прежнее место в том же центрированном ряду.
- Не проверено переключение на лету: `setCompactMode()` эмитит `compactModeChanged` только при реальном
  изменении значения (то же замечание было в заметке 5б); `layoutButtons()` вызывается из `paintEvent`,
  поэтому при следующей перерисовке раскладка обязана пересчитаться.

**Что было до правки (для отката).**
`topmenuwidget.h`: не было объявления `panelButtonHidden`.
`topmenuwidget.cpp`: не было константы `RatingKey`; в списке панельных кнопок стоял литерал
`u"Rating"_s`; в `layoutButtons()` сумма ширин считалась по всем `isPanel(btn)` без исключений, а
расстановка была безусловной (`m_buttons[i].rect = {panelX, y, size.width(), size.height()};`).
Откат = вернуть эти строки и удалить `panelButtonHidden` из обоих файлов.

### Задача 6е: компактная нижняя панель без кружка, плавный hover (сделано, локально не собрано)

Файлы: `src/lowerbarwidget.cpp` (все правки отрисовки и анимации) и `src/lowerbarwidget.h` (поля
`Button`, константа `CompactHoverMs` переиспользована, объявление `startButtonFade`). Некомпактная
раскладка не тронута по строкам: её ветка `metrics()`/`paintEvent` осталась как была, `drawButton`
по-прежнему читает `hoverAlpha`/`downAlpha` из альфа-таймера, а новые поля `Button` заполняются
только в компактном режиме.

1. **Подложка-кружок убрана.** В `drawCompactButton` удалена ветка
   `else if(btn.hoverAlpha > 0 || btn.downAlpha > 0)`, которая рисовала белый круг
   `QColor{255,255,255,30*alpha}` за иконкой у `PlaybackOrder`, `Prev`, `Next` и `Volume`. Теперь
   эти кнопки ведут себя как `Play/Pause`: меняется только цвет значка (у `Play/Pause` — заливка
   круга), никакой подложки за иконкой нет. Тёмная обводка `QColor{0,0,0,90}` на 2 px больше круга
   у `Play/Pause` **сохранена**: это не hover-подложка, а разделитель кнопки с тёмным фоном из 4а.
2. **Плавная анимация hover в обе стороны, 120 мс.** У каждой кнопки в `Button` появились
   `hoverProgress`, `downProgress` (0..1), `fadeState` и две `QVariantAnimation*` (`hoverAnim`,
   `downAnim`), создаваемые в конструкторе той же лямбдой `makeHoverAnim`, что и анимации ползунков
   (та же длительность `CompactHoverMs = 120` и `QEasingCurve::OutCubic`). `setButtonState()` в
   компактном режиме больше не запускает альфа-таймер: он сравнивает `fadeState` с целевым
   состоянием и при изменении зовёт `startButtonFade()`, который **перезапускает анимацию от
   текущего значения** (`setStartValue(progress)`), поэтому уход курсора назад плавно разворачивает
   уже начатую анимацию, а не начинает её заново.
3. **Почему не альфа-таймер.** Прежняя схема (`HoverInStep = 40`, `TimerDelay = 25`) доходила до
   255 за 7 шагов, но **при уходе курсора** `leaveEvent` вызывал `setButtonState(-1, 0)`, и альфа
   падала шагами по 15 — то есть около 17 шагов ≈ 425 мс, с видимым «доездом» в конце. Новая схема
   даёт ровно 120 мс в обе стороны и без ступенек. Альфа-таймер оставлен для некомпактной
   раскладки, `timerEvent` не тронут.
4. **Уход курсора без задержки.** Два места:
   - `leaveEvent` уже вызывал `setButtonState(-1, 0)` — теперь это запускает плавный возврат сразу;
   - `mouseMoveEvent`, ветка `m_pressedButton >= 0` (кнопка нажата, курсор ушёл с неё): добавлено
     `setButtonState(m_pressedButton, hovered == m_pressedButton ? 2 : 0)`. Раньше в этой ветке не
     делалось ничего, и зажатая кнопка оставалась «нажатой» до `mouseReleaseEvent`, а если курсор
     уходил за пределы виджета, возврат начинался только по `leaveEvent` (или вообще по отпусканию
     мыши). Теперь возврат стартует в тот же момент, когда курсор сошёл с кнопки, а возврат курсора
     **на** зажатую кнопку снова включает нажатую подсветку. `setButtonState()` игнорирует состояние,
     к которому кнопка уже идёт, поэтому анимация не перезапускается на каждом движении мыши.
5. **Плавный цвет, а не рывок.** В `drawCompactButton` цвет теперь не переключается на
   `accentHover(...)` при первом же ненулевом прогрессе, а **смешивается** с базовым акцентом новой
   функцией `blendColor(from, to, t)` в анонимном пространстве имён. Смешивание идёт в HSL
   (`getHslF`/`fromHslF`): `accentHover` меняет светлоту через `lighter/darker`, и покомпонентное
   смешивание RGB шло бы «через серый». Нажатую подсветку накладываем поверх наведённой
   (`blendColor(blendColor(accent, hoverShade, hover), pressedShade, down)`), поэтому нажатие
   зажатой кнопки не «перепрыгивает» через промежуточные оттенки.
6. **Mute на кнопке громкости (пункт 3 задания).** `toggleMute()` не менялся по логике (сохранение
   позиции ползунка, 0, возврат), но проверено и зафиксировано: `m_muted` не связан с
   `hoverProgress`/`downProgress`, поэтому переключение mute и наведение на динамик не конфликтуют —
   оба работают через цвет одного и того же значка: наведение/нажатие подмешивают оттенок акцента,
   mute опускает прозрачность значка до 45%. Подписка на `Settings::Core::OutputVolume` не трогает
   прогрессы кнопки, поэтому mute, выставленный кликом, не сбрасывает hover-анимацию.
7. **Правка после отчёта: диагональная черта при mute убрана** (просьба человека: «раз сам значок
   будет менять цвет»). Из `drawCompactButton` удалён блок `if(isVolume && m_muted) { ... drawLine ... }`
   вместе с `QPen slash`; комментарий к `SymVolume` в анонимном пространстве имён переписан
   (больше не обещает черту). Прозрачность значка при mute понижена с 55% до **45%**: черты больше
   нет, и именно прозрачность теперь единственный признак mute, а на тёмном фоне 55% было бы почти
   незаметно рядом с hover-оттенком. Свободный `iconColour.setAlphaF(0.85F)` (он существовал только
   ради черты) удалён. `#include <QPen>` оставлен: он нужен старому коду (`p.setPen(QPen{pal.g(...)})`
   в `paintEvent` и `QPen{ellipse, lineW}` в `drawButton`), поэтому include не убирался.

**Проверка include (обязательная).** Классы, использованные как полный тип, и их заголовки:
- `QVariantAnimation` — в `.h` уже был `#include <QVariantAnimation>`; в `.cpp` приходит через `.h`.
  Новые поля `Button::hoverAnim`/`downAnim` — указатели, для них достаточно объявления из `.h`.
- `QVariant` (`value.toDouble()`) — `#include <QVariant>` уже есть (5г/5д).
- `QEasingCurve` (`QEasingCurve::OutCubic`) — `#include <QEasingCurve>` уже есть.
- `QColor` (`blendColor`, `accentHover`, `QColor::fromHslF`, `getHslF`) — `#include <QColor>` уже есть.
- `QPen` — после удаления черты в `drawCompactButton` больше не используется, **но `#include <QPen>`
  оставлен намеренно**: `QPen` как полный тип остался в двух других местах этого же файла —
  `p.setPen(QPen{pal.g(u"volumeBarFrame"_s), 1})` в `paintEvent` (некомпактная полоса громкости) и
  `QPen{ellipse, lineW}` в лямбде `drawLayer` внутри `drawButton`. Удалять include было бы ошибкой.
- `std::clamp` в `blendColor` — `#include <algorithm>` уже есть; `std::max`/`std::min`/`std::round`
  в файле остаются (в частности `std::max` в `accentHover`-соседнем коде и в отрисовке полос),
  подключены через `<algorithm>` и `<cmath>`.
- `float`/`double` — встроенные типы, ничего не требуют.
- Новых типов fooyin не вводилось, API не выдумывался: использованы только `QVariantAnimation`,
  `QColor` и существующий `m_theme->compactAccent()`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6e: no hover circle in the compact bar, 120 ms colour fade»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что `getHslF` с восемью `float`-переменными и
  `QColor::fromHslF` с четырьмя аргументами компилируются так, как задумано (прочитано, не собрано),
  и что `blendColor` не конфликтует с одноимёнными именами в других единицах трансляции (функция в
  анонимном пространстве имён, но имя короткое).
- Визуально не проверено главное: исчезла ли подложка у `PlaybackOrder`, `Prev`, `Next`, `Volume`
  и достаточно ли одного изменения цвета значка, чтобы наведение читалось на тёмном фоне.
- Не проверено, заметны ли 120 мс: при `OutCubic` основная часть изменения приходится на первые
  ~50 мс, поэтому «плавность» на глаз может выглядеть как быстрый, но не резкий переход. Если
  покажется резко, менять надо только `CompactHoverMs` (сейчас 120, разрешённый диапазон 120–150).
- Не проверено, не «залипает» ли нажатая подсветка при быстром клике с уходом курсора: логика
  разведена по `mousePressEvent`/`mouseMoveEvent`/`mouseReleaseEvent`/`leaveEvent`, но на живом окне
  это не смотрелось.
- Не проверено, как выглядит mute вместе с наведением: прозрачность 45% подобрана арифметикой, на
  реальном размере глифа 30 px не смотрелась. Черты больше нет, поэтому если mute окажется
  незаметным — менять надо только эту одну цифру (`glyphColour.setAlphaF(0.45F)`).
- Не проверено, что HSL-смешивание не даёт промежуточного «серого» на белом акценте (5а: для серых
  обложек акцент белый): у белого `hue = -1`, ветка `achromatic` возвращает `h = 0`, то есть
  смешивание идёт по светлоте, как и задумано. Проверено чтением, не сборкой.
- Отдельно проверено и исправлено чтением: разность оттенков `dh` при коротком обходе круга может
  увести `h` за пределы `[0, 1)` (например, с 0.02 к 0.98), а `QColor::fromHslF` трактует
  отрицательный оттенок как «нет оттенка» — поэтому в конце стоит заворот `h` обратно в диапазон.

### Задача 6е: что было до правки (для отката)

`lowerbarwidget.h`: в `struct Button` не было `hoverProgress`, `downProgress`, `fadeState`,
`hoverAnim`, `downAnim`; не было объявления `startButtonFade`. Комментарий `CompactHoverMs` говорил
только про рост ручки.
`lowerbarwidget.cpp`: не было функции `blendColor`; в конструкторе не было цикла
`for(auto& btn : m_buttons) { makeHoverAnim(btn.hoverAnim, ...); }`; `setButtonState()` всегда шла
через альфа-таймер; `drawCompactButton` содержал ветку `else if(btn.hoverAlpha > 0 || btn.downAlpha > 0)`
с белым кругом за иконкой и читал `btn.hoverAlpha`/`btn.downAlpha` для цвета значка; в
`mouseMoveEvent` не было ветки `else if(compact())` для `m_pressedButton`; в комментарии
`toggleMute()` не было пояснения про mute и hover; при `m_muted` значок затемнялся до 55% и поверх
него рисовалась диагональная черта (`QPen slash` + `drawLine`, плюс `iconColour.setAlphaF(0.85F)`
для черты).
Откат = вернуть эти строки и удалить новые поля/функции/цикл.

## Карта кода

**Сборка.** `CMakeLists.txt` — в `fooyin-georgia-main/` (корень CMake, не корень git). Workflow — только `.github/workflows/build.yml` **в корне репозитория** (в подпапке GitHub его не видит); для `run:` задан `defaults.run.working-directory: fooyin-georgia-main`.
`create_fooyin_plugin` → `build/fyplugin_georgia.dll`; `package_plugin` → `build/fooyin-georgia-windows-x64.fyplugin`; Qt6Qml.dll едет в архив через `RUNTIME_FILES`. Размеры — `m_theme->scale()` (дробные) и `scaleI()` (целые).

**src/ — по строке на файл** (`.h` лежит рядом с `.cpp`):
- `georgiaplugin.cpp/.h` — вход плагина; **`registerLayout` — в конце `registerWidget` (129)**,
  JSON `SplitterVertical[GeorgiaTopMenu, GeorgiaMain, GeorgiaLowerBar]`; там же чистит старый `Georgia.fyl`.
  **После фазы 2в:** в `namespace {}` перед `splitterState` лежит `RoundedCornersFilter` (только под
  `Q_OS_WIN`), он ставится фильтром событий на главное окно рядом с `FramelessWindowHint`; в
  `CMakeLists.txt` цель `georgia` линкуется с `dwmapi`. Строки ниже сдвинулись примерно на +33.
- `georgiatheme.cpp/.h` — состояние темы. **Настройки, меняющие панели:** `m_sidePanel` (по умолчанию `Playlist`), `m_detailsShown`, `m_lyricsShown`, `libraryFullLayout`; плюс `themeKey`, `spinDiscArt`. **Сигнал `panelChanged()`** эмитится из `toggleSidePanel`, `setDetailsShown`, `setLyricsShown`, `setLyricsFullLayout`, `setLibraryFullLayout` (142–223); ещё `paletteChanged`, `coverChanged`, `trackChanged`. Методы: `handleTrackChanged`, `requestCover`, `applyCover`, `cycleAlbumArt`, `recomputeColours`, `loadFonts`. Здесь же `enum class SidePanel {Playlist, Library, Biography}`. **После 4а:** `compactAccent()` и `static onAccent()` сразу после `setCompactMode()`; include `QColor` и `algorithm` добавлены явно. **После 6в:** `showArtistInLibrary(const Track&)` и `showAlbumInLibrary(const Track&)` — те же переходы состояния, что у кнопки `Library` (снимают `m_detailsShown`/`m_lyricsShown`/`m_playlistShown`, ставят `m_sidePanel = Library`), но **без** обратного закрытия панели; после `panelChanged()` эмитят `libraryArtistRequested(Track)` / `libraryAlbumRequested(Track)`, которые `MainPanelWidget` связывает с `LibraryWidget::revealArtist`/`revealAlbum`.
- `topmenuwidget.cpp/.h` — верхнее меню. **`m_buttons` строится в конструкторе (94–104):** `Menu`, пункты `MenuButtons`, `Options`, панельные `Details/Library/Biography/Lyrics/Rating`, `Minimize/Maximize/Close`. **После 5б:** `updatePanelButtons()` переименовывает ту же кнопку `Biography` → `Playlist` в компактном режиме (и обратно), вызывается в конструкторе и по `compactModeChanged`; `openMenu` получил ветку `"Playlist"_L1` → `setPlaylistShown(!playlistShown())`. **После правки «Rating в компактном режиме»:** `panelButtonHidden(key)` = `compactMode() && key == RatingKey`; в `layoutButtons()` скрытая кнопка не входит в `total` и получает пустой `QRectF` (остальные не сдвигаются), поэтому ряд `Details/Library/Playlist/Lyrics` центрируется без зазора справа. Ветка `Rating` в `openMenu()` не тронута. Размеры — `layout()` (~433), отрисовка — `paintEvent` (463). **Клик меняет панель в `openMenu(index)`** (индекс по `m_buttons[i].rect.contains(pos)`, ~552, вызов из `mouseReleaseEvent`): `Details` → `setDetailsShown(!detailsShown())`, `Library`/`Biography` → `toggleSidePanel(SidePanel::…)`, `Lyrics` → `setLyricsShown(…)`, `Rating` → меню, `Menu`/`Options` → `setExpanded`/QMenu, системные → `triggerCaption`.
- `mainpanelwidget.cpp/.h` — центр. **`updatePanels()` (134):** читает `lyricsShown()`, `sidePanel()`, `detailsShown()`, `libraryFullLayout()`; `fullLibrary = showLibrary && libraryFullLayout()` (155); обложка скрыта при `details || fullLibrary` (157); библиотека — весь `rect()` в полном режиме, иначе правая половина (159–160); в конце `placeLyrics()` и `FadeOverlay`. Подписан на `panelChanged` (85). **`resizeEvent` (281)** — раскладка обложка/плейлист: `half = width()/2`, обложка `0,0,half,height`, плейлист и биография `half,0,width-half,height`, детали и проводник — весь `rect()`, библиотека — правая половина либо весь `rect()` при `libraryFullLayout()`. **После 6в:** в конструкторе `m_library` приводится `qobject_cast<LibraryWidget*>` и на него подписываются `GeorgiaTheme::libraryArtistRequested`/`libraryAlbumRequested`; добавлен `#include "librarywidget.h"`.
- `lowerbarwidget.cpp/.h` — нижняя панель, всё вручную. **Метрики:** `struct Metrics` (в `.h`) заполняется в **`metrics()` (194)**: `seekbarX/W/H/Y`, `btnSize`, `btnSpacing`, `btnY`, `volumeBar`, `edgeMargin`, `textMargin`; высота — `updateFixedHeight()` (189), `setFixedHeight(scaleI(120))`. **Кнопки:** `layoutButtons()` (223); в `paintEvent` (242) вызовы `drawButton(...)` (420–425), сама отрисовка — `drawButton` (453). Текст и seekbar — `paintEvent` (~321, ~395); перемотка — `m_seeking`, `inSeekbar`. **После фазы 2б:** значок центрируется в `drawButton`/`drawLayer` по `tightBoundingRect`; номер трека не выводится (`trackNumber` помечена `[[maybe_unused]]`); `oneLine = false`, `twoLines = true`. Номера строк ниже — до правок. **После 4а:** в `paintCompact` и `drawCompactButton` акцент берётся из `m_theme->compactAccent()` (локальная `pal` там удалена); круг play/pause получил тёмную обводку `QColor{0,0,0,90}` на 2 px больше круга. **После 4б:** в компактной ветке `metrics()` высота `volumeBar` = `m.seekbarH`, ширина `clamp(..., scale(60), scale(100))`; в `paintCompact` полоса громкости рисуется всегда (без `m_volumeReveal`), стиль сикбара + ручка `seekbarKnob*0.8`; значок динамика в компактном режиме декоративен (`decorativeVolume`); в `triggerButton`/`mouseMoveEvent`/`mousePressEvent`/`wheelEvent` вместо `m_showVolumeBar` стоит `(compact() || m_showVolumeBar)`.
  **После 5г+5д:** `CompactHeight = 186`, `CompactLayoutVersion = 2`. Компактная ветка `metrics()`
  собирает панель снизу вверх (время 24, кнопки 64, название 28, артист 22, зазоры 14/16/18, зазор
  артист→кнопки = остаток высоты в `0..20`, при 186 равен нулю). Кнопки: круг play/pause 64,
  остальные — глиф 30 в области 48, центры через 88 (в узком окне до 64); `CompactButtons` теперь
  **четыре** кнопки, Volume вынесена в группу у правого края (`m.volumeGlyph`, отступ 28, ползунок 130).
  Ладдер на узком окне: шаг → 64, ползунок → 80, затем значок динамика убирается. Полосы: толщина 6
  (при наведении 8), ручка 6/9/10, анимация 120 мс (`startBarHover` + `compactKnobRadius` +
  `compactSliderThickness`), состояние сбрасывается в `leaveEvent`; `inVolumeBar` получила компактную
  ветку (±12 px от центральной линии). В `georgiaplugin.cpp` проверка `Georgia.fyl` читает **значение**
  маркера, а не только его имя, поэтому раскладка со старой высотой 170 заменяется автоматически.
  **После 6а:** центр кнопки Play/Pause — ровно `width() / 2`, остальные три кнопки ставятся вокруг
  неё шагом `m.btnStep` (`cx = centre + btnStep * (i - playIndex)` в `layoutButtons()`), поэтому ряд
  больше не зависит от группы громкости и не съезжает влево; правый край ряда для ладдера считается
  как `ww/2 + btnSize/2 + step * (shown - 1 - playIndex)`. **После 6ж:** шкала громкости снова
  **прямая**: функций `sliderToVolume`/`volumeToSlider` в файле больше нет, `setVolumeFromX()` пишет
  позицию ползунка как есть, колесо двигает значение на `steps * 0.02`, а ручка и заливка (обе ветки:
  `paintEvent` и `paintCompact`) считаются как `ширина * volume`. **После 6б-доп:** значок динамика в
  компактном режиме снова кнопка
  (`PointingHandCursor`, hover-подсветка) и переключает mute через `toggleMute()`: позиция ползунка
  сохраняется в `m_volumeBeforeMute`, громкость ставится в 0, при mute значок затемняется
  (в `Reborn-Symbols` нет `U+F027`, поэтому состояние показывает цвет, а не другой глиф), ручное
  движение ползунка и колесо
  сбрасывают `m_muted`. Раньше курсор над динамиком был `Qt::ArrowCursor`, а клик ничего не делал.
  **После 6в:** `Metrics::titleRect`/`artistRect` считаются в компактной ветке `metrics()` (там же,
  где `titleY`), `paintCompact` рисует название и артиста в эти прямоугольники, `linkAt(pos)` решает
  `ArtistLink`/`TitleLink`/`NoLink` только при `compact() && isPlaying() && track().isValid()`,
  `mouseMoveEvent` даёт над строками `Qt::PointingHandCursor`, а `mousePressEvent`/`mouseReleaseEvent`
  открывают ссылку через `openLibraryLink()` → `m_theme->showArtistInLibrary()` /
  `showAlbumInLibrary()` (поле `m_pressedLink` держит нажатую строку). Ссылки проверяются **после**
  кнопок, ползунка громкости и сикбара, поэтому перетаскивание работает как раньше.
  **После 6е:** подложка-кружок за иконкой у `PlaybackOrder`/`Prev`/`Next`/`Volume` убрана — в
  `drawCompactButton` остался только цвет значка (у `Play/Pause` — заливка круга), то есть эти
  кнопки ведут себя как `Play/Pause`. Цвет плавно смешивается функцией `blendColor(from, to, t)`
  (HSL, анонимное пространство имён) по прогрессам `Button::hoverProgress`/`downProgress`, которыми
  управляют две `QVariantAnimation` на кнопку (120 мс, `OutCubic`), создаваемые в конструкторе тем же
  `makeHoverAnim`, что и анимации ползунков; `setButtonState()` в компактном режиме вместо
  альфа-таймера зовёт `startButtonFade()` (перезапуск анимации от текущего значения, поэтому
  разворот плавный); в `mouseMoveEvent` при зажатой кнопке состояние пересчитывается на каждом
  движении (`hovered == m_pressedButton ? 2 : 0`), поэтому возврат стартует сразу при уходе курсора
  с кнопки, а не по отпусканию. Альфа-таймер (`timerEvent`, `hoverAlpha`/`downAlpha`) остался только
  для некомпактной раскладки, `drawButton` не менялся. При `m_muted` значок динамика затемняется до
  45% (черты нет — правка после отчёта, см. пункт 7 заметки 6е).
- `lyricswidget.cpp/.h` — текст песни. **Размытие обложки — `updateBlurredCover()` (476)**, подключено к `m_theme->coverChanged` (84): обложка → 24×24, затем 12×12 → 48×48 (`SmoothTransformation`), растягивается и затемняется; результат — `m_blurred` (`QPixmap`), рисуется в `paintEvent` (~781). **После 4в:** в `paintModern` при `m_theme->compactMode()` фон рисует общий `Backdrop` (`m_theme->backdrop()->paint(p, this)`), `m_blurred` и его затемнение `0,0,0,115` в компактном режиме не используются (остались для некомпактного); белый цвет текста выбирается по `!m_blurred.isNull() || compact`; в конструкторе добавлена подписка на `Backdrop::changed`; добавлены `#include "backdropwidget.h"` и `#include <QColor>`.
- `artworkwidget.cpp/.h` — обложка: `updateScaled()` (95), `paintEvent` (157), `resizeEvent` (66), `wheelEvent` (73), `mouseDoubleClickEvent` (83, `cycleAlbumArt`).
- `colorengine.cpp/.h` — `Palette`, `ColorEngine`: `QJSEngine` выполняет `:/georgia/georgia-colors.js`, `compute(...)` (97) зовёт `georgiaComputeColors`. **Отсюда зависимость от Qt6Qml.dll.**
- `colorscheme.cpp/.h` — `SchemeColour`, `extractColourScheme(QImage, maxCount, minChroma)` (81): цвета обложки.
- `playlistwidget.cpp/.h` — плейлист (1834 строки): строки, обложки, drag&drop, меню, пресеты.
  **После 5б:** в компактном режиме это полноэкранная страница (`MainPanelWidget` даёт ей `rect()`,
  когда `playlistShown()`), фон — общий `Backdrop`, цвета из `glassstyle.h`; играющий трек —
  `Glass::rowAccent(accent)` + боковая отметка акцентом. Макет списка не менялся.
- `librarywidget.cpp/.h` — библиотека fooyin в оформлении Georgia. **После 4г:** в компактном режиме фон — общий `Backdrop`, цвета из `glassstyle.h`; раскраска поиска вынесена в лямбду `applySearchPalette`; `rowStripes` отключены. **После 6б:** `showEvent` отдаёт фокус полю поиска (автофокус при открытии Library), а `keyPressEvent` пробрасывает печатные символы и `Backspace`/`Delete` в поле, если фокус у панели; боковой ползунок вынесен в `scrollThumbHeight/scrollThumbTop/scrollTrack/inScrollbar/drawScrollbar`, перетаскивается в `mousePress/Move/ReleaseEvent` (`m_scrollbarDrag`, `m_scrollbarGrab`), хитбокс 16 px у правого края, бегунок виден в полосе и при перетаскивании. **После 6в:** публичные `revealArtist(const Track&)` и `revealAlbum(const Track&)` — переход из нижней панели. Оба работают через **существующий** поиск-фильтр (`m_search` + `rebuild`) и существующее раскрытие узлов (`expandTo` → `Node::expanded` + `flatten`), ничего нового не выдумано; `m_searchTimer` стал полем (переход его останавливает, иначе отложенный `rebuild` снял бы выделение), `nodeForTrack` ищет лист трека обходом `m_root` по `Track::id()`, `scrollToRow` доводит список через `setScroll(..., false)`. `revealAlbum` при включённой сетке альбомов на текущую сессию переключает панель в дерево (`m_grid = false`, настройка `Georgia/LibraryGrid` не перезаписывается), потому что строк треков в сетке нет.
- `explorerwidget.cpp/.h` — панель Library Explorer (`QWidget`, не `FyWidget`). **После 4г:** в `updateColours()` при компактном режиме структура `Colours m_col` переопределяется цветами из `glassstyle.h`; фон — общий `Backdrop`.
- `detailswidget.cpp/.h` — вкладка Details (`struct GridRow`). **После 4г:** `renderStatic` в компактном режиме рисует общий `Backdrop`, не рисует `detailsBg` и тень диска, берёт белые логотипы; подписки на `Backdrop::changed`/`compactModeChanged` идут на `invalidateStatic` (статика кэшируется). **После 5е:** в компактном режиме отдельный вертикальный макет — `struct CompactLayout` (прямоугольники + шрифты) считается в `compactLayout()`, рисуется в `renderCompact()`; `updateArt()`/`updateDiscArt()` берут `m_artRect`/`m_discRect` из него (квадратная обложка ~33% ширины, диск выступает на треть вправо); `gridRows()` в компактном режиме подменяет подписи (`Release date`, `Playing list`), убирает возраст дат и логотипы, даёт `10 / 13`; `paintEvent` скругляет обложку на 14 px; подписка на `compactModeChanged` вызывает `updateArt()`. **После 6г:** `paintEvent` перед скруглённой обложкой рисует мягкую тень — 6 слоёв `drawRoundedRect` с ростом `scale(8)*i/6`, альфой до 40 и смещением вниз `scale(3)`; `gridRows()` при `compact` возвращает ровно пять строк `Year, Track, Genre, Codec, Data` (фильтр `std::find_if` по статическому вектору `wanted`), а полная дата релиза в компактном режиме сокращается до года под подписью `Year` (`date.left(4)`). `.h` не менялся.
- `biographywidget.cpp/.h` — биография артиста, текст по сети (`QNetworkAccessManager`). **После 4г:** в компактном режиме фон — общий `Backdrop`, текст светлый.
- `glassstyle.h` — **новый в 4г.** Пространство имён `Glass` (7 inline-функций цвета) — единый источник цветов компактного режима для Library, Biography, Details, Explorer (и ориентир для Lyrics). В `CMakeLists.txt` добавлен в `SOURCES`.

### Задача 6ж: возврат прямой шкалы громкости (сделано, локально не собрано)

Файлы: `src/lowerbarwidget.cpp` (все правки логики) и `src/lowerbarwidget.h` (только комментарий к
полю). Человек попросил убрать нелинейную кривую, добавленную в 6а, и вернуть **стандартное прямое
(линейное) преобразование** между позицией ползунка (0.0..1.0) и значением громкости плеера.
Некомпактная (старая Georgia) раскладка не переписана: её ветка `metrics()`/`paintEvent` осталась как
была, а изменились только те пять мест, которые читали кривую (полоса громкости в `paintEvent`,
полоса и ручка в `paintCompact`, `setVolumeFromX`, `toggleMute`, `wheelEvent`) — и в некомпактном
режиме они теперь работают так же прямо, как в компактном. Ничего из старого поведения не удалено,
кроме самой кривой (правило 6).

1. **Удалены обе функции кривой** из анонимного пространства имён: `sliderToVolume(pos) = pos³` и
   `volumeToSlider(volume) = ∛volume`. Вместе с ними убран комментарий 6а, который объяснял, зачем
   кривая нужна. **Ни одной ссылки на эти имена в файле не осталось** (проверено поиском по
   `sliderToVolume|volumeToSlider|cbrt`): после правки их нет ни в вызовах, ни в комментариях.
  (Исключение — эта заметка и заметки 6а/6б-доп в `STATUS.md`: они описывают историю и упоминают
  имена намеренно; в коде `src/` их нет.)
2. **`setVolumeFromX()`** (клик и перетаскивание ползунка) пишет позицию как есть:
   `settings()->set<Settings::Core::OutputVolume>(pos)`, где `pos = clamp((x - volumeBar.x()) / width, 0, 1)`.
   То есть **позиция ползунка = значение громкости**, как в стандартном поведении.
3. **Отрисовка ручки и заливки — обе ветки.** В `paintCompact` (компактный режим) `fillW2 =
   std::floor(v.width() * volume)` (промежуточная переменная `slider` удалена), в `paintEvent`
   (некомпактная полоса громкости) `fillW = std::ceil(v.width() * volume)`. Раньше обе считались по
   `volumeToSlider(volume)`. Это и есть «позиция напрямую соответствует текущему значению»: ручка
   стоит на `volume * ширина`, а клик по этой же точке даёт то же значение — ручка не «прыгает» при
   внешнем изменении громкости (другое приложение, fooyin, горячая клавиша).
4. **Колесо** двигает значение на один и тот же шаг в любом месте шкалы:
   `set<OutputVolume>(std::clamp(v + steps * 0.02, 0.0, 1.0))`, где `v` — текущее значение. Раньше
   колесо двигало **позицию** (`volumeToSlider(v) + steps * 0.02`) и переводило её обратно кубом.
   Шаг 2% сохранён, как и в 6а.
5. **Toggle-mute по клику на динамик продолжает работать, и теперь без потери точности.**
   `toggleMute()` больше не переводит громкость в «позицию ползунка» и обратно: при выключении
   звука запоминается **само значение** громкости (`m_volumeBeforeMute = volume`), при повторном
   клике оно возвращается ровно как было (`set<OutputVolume>(m_volumeBeforeMute)`), а если
   сохранённого значения нет — ставится середина шкалы (`0.5`). Раньше сохранение и восстановление
   шли через `volumeToSlider`/`sliderToVolume`, то есть через `∛` и `³`, и это давало расхождение в
   младшем бите (в заметке 6б-доп это было записано как «не проверено»). Условия веток не менялись:
   `if(!m_muted && volume > 0.0)` — выключить, иначе восстановить; `m_muted` по-прежнему сбрасывается
   в `setVolumeFromX()`, в `wheelEvent()` и в подписке на `Settings::Core::OutputVolume` при
   `volume > 0.0`, поэтому значок не врёт. Вид значка при mute (`glyphColour.setAlphaF(0.45F)`) и
   вся анимация 6е не тронуты.
6. **`lowerbarwidget.h`** — правка только в комментарии к `m_volumeBeforeMute`: поле теперь хранит
   значение громкости, а не «позицию ползунка» (при прямой шкале это одно и то же число, и в
   комментарии это сказано). Ни новых полей, ни новых методов, ни изменений в объявлениях нет,
   поэтому размер класса не изменился. Константы, метрики, ладдер, сикбар, ссылки 6в, hover 6е —
   не тронуты.

**Проверка include (обязательная).** Правка **удаляет** код, а не добавляет: новых типов не введено
ни одного, поэтому новых `#include` не потребовалось. Проверено по списку включений:
- `std::cbrt` больше не используется — `#include <cmath>` **оставлен**, потому что оттуда же берутся
  `std::floor` (строки 803, 873), `std::ceil` (727), `std::round` (много мест); удалять include было
  бы ошибкой.
- `std::clamp` — `#include <algorithm>` **оставлен**: используется в `blendColor` (102),
  `setVolumeFromX` (1230), `wheelEvent` (1481), `toggleMute` (1248), `paintCompact` (872) и др.
  `std::max`/`std::min` оттуда же (метрики, таймер).
- `Settings::Core::OutputVolume` — `#include <core/coresettings.h>` (строка 6) уже был; новых
  вызовов API не добавлено, только убраны два вызова-обёртки.
- `QColor`, `QRectF`, `QPointF`, `QFontMetricsF`, `QPen`, `QVariant`, `QJsonObject`, `QMouseEvent` —
  подключены явно и в правке не участвуют (задача их не касается).
- `double`, `int`, `uint64_t` — встроенные типы.
- `GeorgiaTheme`, `Metrics`, `Btn`, `Button` — свои типы, `"georgiatheme.h"` и `lowerbarwidget.h`
  уже подключены.
- Классов, используемых как **полный тип** без заголовка, правка не вводит: единственный новый код —
  присваивания и арифметика над уже существующими `double`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Task 6zh: linear volume slider»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что после удаления функций не осталось «висячих» имён
  (проверено текстовым поиском по `src/`, но не компилятором) и что удаление `const double slider`
  не задело соседние строки (сверено по диффу: в `.cpp` 18 добавленных строк против 39 удалённых —
  разница и есть тело двух удалённых функций и комментарий 6а).
- Визуально не проверено главное: что ручка громкости теперь стоит ровно на `volume * ширина`
  полосы и что клик по этой же точке даёт то же значение (на живом окне не смотрелось).
- Не проверено, что возврат к прямой шкале ощущается человеком как «стандартное поведение»: при
  прямой шкале середина ползунка — это половина амплитуды, то есть **громче**, чем было при кубе
  (там середина давала ~12.5% амплитуды). Если человек ожидал «как в fooyin», надо сверить, как
  ведёт себя штатная громкость fooyin; это ожидание, а не измеренный факт.
- Не проверено, что mute теперь восстанавливает громкость **бит в бит**: значение сохраняется и
  возвращается одним и тем же `double`, без `∛`/`³`, поэтому расхождения быть не должно — но на
  живом окне это не измерялось.
- Не проверено, не мешает ли подписка на `Settings::Core::OutputVolume` (сброс `m_muted` при
  `volume > 0.0`) восстановлению после mute: сигнал приходит и после `set(0.0)`, но условие `> 0.0`
  его не ловит; после восстановления громкость `> 0`, и `m_muted` уже сброшен вручную — логика та же,
  что была в 6б-доп, и она не менялась.
- `wheelEvent()` при прямой шкале может давать чуть другую «ощущаемую» скорость на низких уровнях,
  чем при кубической: шаг 2% амплитуды на тихом уровне слышен слабее. Это следствие прямой шкалы, а
  не дефект; на реальных треках не проверялось.

### Задача 6ж: что было до правки (для отката)

`lowerbarwidget.cpp`: в анонимном пространстве имён перед `trackArtist` были две функции —
`sliderToVolume(double pos)` (`const double p = std::clamp(pos, 0.0, 1.0); return p * p * p;`) и
`volumeToSlider(double volume)` (`return std::cbrt(std::clamp(volume, 0.0, 1.0));`) — вместе с
комментарием 6а о кубической кривой. В `paintEvent` (некомпактная полоса громкости) было
`const double fillW = std::ceil(v.width() * volumeToSlider(volume));` с комментарием 6а; в
`paintCompact` — `const double slider = volumeToSlider(volume); const double fillW2 =
std::floor(v.width() * slider);` с комментарием 6а; в `setVolumeFromX()` —
`set<Settings::Core::OutputVolume>(sliderToVolume(pos))`; в `toggleMute()` —
`m_volumeBeforeMute = volumeToSlider(volume)`, локальная `const double slider = ...` и
`set<Settings::Core::OutputVolume>(sliderToVolume(slider))`; в `wheelEvent()` —
`set<Settings::Core::OutputVolume>(sliderToVolume(std::clamp(volumeToSlider(v) + steps * 0.02, 0.0, 1.0)))`.
`lowerbarwidget.h`: комментарий к `m_volumeBeforeMute` говорил «the slider position (0..1)».
Откат = вернуть эти строки и обе функции; поле `m_volumeBeforeMute` и его тип менять не нужно
(при прямой шкале там лежит то же число, что и раньше лежало как позиция).

### Правка после 6ж: системный пункт Library скрыт из раскрытого Menu (сделано, локально не собрано)

Пользователь попросил убрать дубль: при раскрытии `Menu` в верхней панели появлялись системные
пункты fooyin, и рядом с панельной кнопкой `Library` оказывались две `Library`. Правки только в
`src/topmenuwidget.cpp`; `src/topmenuwidget.h` не менялся. Другие разделы (панель, библиотека,
поиск/навигация) не затронуты.

1. **`MenuButtons` (анонимное пространство имён):** убран элемент
   `MenuButton{"Library", Fooyin::Constants::Menus::Library}`. Теперь раскрытый `Menu` показывает
   только `File, Edit, View, Layout, Playback, Help` — системного пункта `Library` в нём нет.
   `m_buttons` и `layoutButtons()` / `paintEvent` / `buttonAt()` не менялись: список раскрытых
   пунктов строится из `MenuButtons`, поэтому число кнопок и центрирование ряда пересчитываются
   сами.
2. **Панельная кнопка `Library` справа не тронута:** её клавиша `"Library"_L1` в
   `m_buttons` по-прежнему добавляется в конструкторе (цикл `for(const QString& key :
   {u"Details"_s, u"Library"_s, ...})`), ветка `openMenu` → `toggleSidePanel(SidePanel::Library)`,
   правый клик по ней (`Library Explorer`), а также поиск и навигация в `LibraryWidget` не
   изменялись.
3. **Действия системного меню `Library` остались доступны.** В ветке `Options` в `openMenu`, сразу
   после последнего пункта (`Fetch biographies...`), добавлен блок: берётся
   `m_actionManager->actionContainer(Constants::Menus::Library)`, и если у него есть `QMenu` с
   непустым списком действий, в меню `Options` добавляется подменю `Library tools`, в которое
   переносятся те же `QAction` (`addActions(systemMenu->actions())`). Это сохраняет доступ к
   сканированию (`Scan for changes`, `Reload tracks`), поиску, настройке библиотеки (`Configure`)
   и остальным действиям из прежнего системного меню — без отдельного верхнеуровневого пункта
   `Library`. Заголовок `Library tools` (не `Library`) выбран, чтобы в раскрытом меню не было
   второй подписи `Library`.
4. **Закрытие `Menu`:** раскрытие/сворачивание по-прежнему только меняет `m_expandProgress` и
   состояние кнопок; геометрия верхней панели и панельных кнопок не зависит от открытых подменю,
   поэтому при закрытии `Menu` панель возвращается в прежнее состояние без смещения кнопок.
   `layoutButtons()` пересчитывает `m_buttons` при каждой перерисовке.

**Проверка include (обязательная).** Классы, использованные как полный тип:
- `ActionContainer` (`m_actionManager->actionContainer(...)`, вызов `->menu()`) — в файле уже был
  `#include <utils/actions/actioncontainer.h>` (строка 12) и уже использовался как полный тип в
  `openMenu` (`auto* container = ...; container->menu()`), новый include не нужен.
- `QMenu` (`QMenu* systemMenu`, `systemMenu->actions()`, `menu->addMenu(...)`, `addActions`) —
  `#include <QMenu>` уже был (строка 20).
- `QAction` (`actions()` возвращает `QList<QAction*>`) — приходит через `<QMenu>`
  (`<QtWidgets/qmenu.h>` включает `<QtGui/qaction.h>`), и в файле уже используется
  (`QAction::triggered`). Новый include не нужен.
- `QList` (`systemMenu->actions()`) — через `<QMenu>`; `isEmpty()`/`addActions()` — методы
  `QList`/`QWidget`, заголовки уже подключены.
- `QString` (`tr("Library tools")`), `Constants::Menus::Library` — из уже подключённых
  `topmenuwidget.h` / `<gui/guiconstants.h>` и `using namespace Qt::StringLiterals`.
- Новых типов fooyin не вводилось, API не выдумывался: использованы существующие
  `ActionManager::actionContainer`, `ActionContainer::menu`, `QMenu::addMenu`,
  `QMenu::addActions`, `QMenu::actions`.

**Локально не собрано** (правило 2). На компьютер человека ничего не устанавливалось (правило 1).
Commit и Push — за человеком (сообщение: «Hide the system Library menu from the top menu»).

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2 — сборка запрещена), ни на GitHub.
  В частности компилятором не проверено, что `ActionContainer*` из `actionContainer()` доступен
  для `menu()` (`QMenu*`) в этом файле так же, как в существующей ветке `else if`.
- Визуально не проверено главное: исчез ли дубль `Library` в раскрытом `Menu` и не появляется ли
  второй `Library` внутри подменю `Options`; что `Library tools` содержит все шесть-семь действий
  прежнего системного меню (включая `Cancel current scan`, который в fooyin скрыт по умолчанию, и
  `Database` как вложенное подменю).
- Не проверено, что `addActions` не «забирает» действия у системного меню насовсем: `QMenu` в
  fooyin — общий объект контейнера (`ActionContainer`), и перенесённые `QAction` остаются в его
  списке; в Qt один и тот же `QAction` можно показывать в нескольких меню. Если после переноса
  системное меню потеряет пункты (или наоборот, подменю окажется пустым), надо заменить `addActions`
  на копирование подменю через `addMenu(systemMenu)`.
- Не проверено, как выглядит подменю `Library tools` в `Options`: порядок пунктов, разделители
  и вложенное `Database` берутся из системного меню как есть.
- Не проверено закрытие `Menu`: смещения панельных кнопок не ожидается (геометрия считается
  заново в `layoutButtons()`), но на живом окне это не смотрелось.

## Up Next: API (шаг 0, TASKS_6.md)

Источник: исходники fooyin тега **v0.15.1** на GitHub (include/core/..., src/core/...), сверено
с установленной у человека версией 0.15.1. Ничего локально не собиралось.

1. **Текущий список и индекс.** `PlaylistHandler::activePlaylist()` возвращает `Playlist*`, у него
   `tracks()` / `playlistTracks()` / `trackCount()` / `currentTrackIndex()` / `currentTrack()` /
   `playlistTrack(int)`. Индекс текущего трека в списке — `Playlist::currentTrackIndex()` либо
   `PlayerController::currentPlaylistTrack().indexInPlaylist` (это `PlaylistTrack` из
   `PlayerController::currentPlaylistTrack()`; поля `playlistId`, `entryId`, `indexInPlaylist`).
   `PlaylistWidget` берёт плейлист так: `CurrentPlaylistController::currentPlaylist()` (если есть) →
   `PlaylistHandler::activePlaylist()` → `playlistByIndex(0)` (playlistwidget.cpp:423–439), а
   `play()`/`playIndex()`/`LowerBarWidget` для вперёд-назад используют `PlayerController::next()`,
   `previous()`, `playMode()`; кнопка режима в `lowerbarwidget.cpp` (около 1281) читает
   `player->playMode()` и пишет `player->setPlayMode(next)`. Сигнал смены режима —
   `PlayerController::playModeChanged(PlayModes)`.
2. **Режимы воспроизведения** — `Playlist::PlayMode` (include/core/playlist/playlist.h):
   `Default=0, RepeatPlaylist=1, RepeatAlbum=2, RepeatTrack=4, ShuffleAlbums=8, ShuffleTracks=16,
   Random=32`; текущий — `PlayerController::playMode()`. Нижняя панель перебирает
   Default → RepeatPlaylist → RepeatTrack → ShuffleTracks → Default.
3. **Порядок при shuffle — ЗАРАНЕЕ ИЗВЕСТЕН.** `PlaylistPrivate` хранит готовую перемешанную
   перестановку индексов `m_trackShuffleOrder` (`Playlist::Private`; создаётся
   `PlaylistPrivate::createShuffleOrder()` через `PlaybackOrder::shuffledTrackIndexes(trackCount,
   currentIndex)` — src/core/playback/playbackorder.cpp, — и поворачивается так, чтобы текущий
   трек был первым). Следующий индекс при `ShuffleTracks` — `handleTrackShuffle(delta, mode, onlyCheck)`
   (src/core/playlist/playlist.cpp): `m_trackShuffleIndex + delta` в этой перестановке; для
   `ShuffleAlbums` — `m_albumShuffleOrder` (группы альбомов, тоже лежит заранее). `Playlist::nextIndexFrom(currentIndex, delta, mode)` делает предпросмотр **без изменения состояния**
   (сохраняет/восстанавливает `NavigationState`), `Playlist::nextTrackFrom(...)` — то же для трека.
   `Playlist::nextTrack(delta, mode)` — предпросмотр от текущего индекса. **Важно:** только
   `Playlist::Random` и shuffle-внутри-альбома (`RepeatAlbum | ShuffleTracks`, там
   `getRandomIndexInAlbum()` вызывает `std::random_device` в момент перехода) выбирают трек
   случайно в момент перехода; для `ShuffleTracks` порядок фиксированный.
   Проверено: `PlayerController` сам предсказывает следующий трек через
   `PlaylistHandler::peekRelativeTrack(mode, 1)` → `PlaylistNavigator::previewRelativeTrack` →
   `Playlist::nextIndex(delta, mode)` (playlisthandler.cpp; playbackordernavigator.cpp).
4. **Ручная очередь.** `PlayerController::playbackQueue()` возвращает `const PlaybackQueue&`:
   `items()` (каждый `PlaybackQueueItem{id, track (PlaylistTrack), origin, sourceOrder}`),
   `tracks()`, `track(i)`, `item(i)`, `trackCount()`, `empty()`, `currentIndex()`,
   `currentItemId()`, `relativeItem(delta, mode)`. Сигналы: `trackQueueChanged(removed, added)`,
   `tracksQueued(tracks, index)`, `tracksDequeued(tracks)`, `trackIndexesDequeued(indexes)`,
   `playbackQueueModeChanged(PlaybackQueueMode)`, `playbackSnapshotChanged`. Два режима
   `PlaybackQueueMode`: `PlaylistWithOverrides` (очередь поверх списка; при старте трека из очереди
   он удаляется из очереди — `commitCurrentTrack`) и `QueueAsPlaybackSource` (очередь — источник
   воспроизведения, сыгранные остаются с курсором, см. `pruneHistory`).
5. **Запуск конкретного трека списка.** `PlaylistWidget::playIndex(index)` (playlistwidget.cpp:1800):
   `Playlist* pl = playlist(); pl->changeCurrentIndex(index); m_theme->player()->startPlayback(pl);`
   (`PlayerController::startPlayback(Playlist*)`). Для трека из очереди — `PlayerController::playQueueItem(PlaybackQueueItemId)`.
6. **Сигналы для обновления.** Смена трека — `PlayerController::currentTrackChanged(Track)` и
   `playlistTrackChanged/Updated(PlaylistTrack)` (и `GeorgiaTheme::trackChanged`); смена/изменение
   списка — `PlaylistHandler::tracksAdded/tracksRemoved/tracksPatched/tracksChanged/tracksUpdated`,
   `playlistUpdated`, `activePlaylistChanged`, `playlistsPopulated`; смена режима —
   `PlayerController::playModeChanged`; очередь — см. п. 4.

**Точка решения (п. 3): порядок при shuffle доступен заранее** (перестановка `m_trackShuffleOrder`),
поэтому шаги 1–3 реализованы. Проверка `Playlist::nextIndexFrom()`: она возвращает индекс на
расстоянии `delta` без изменения перестановки, и это тот самый порядок, который потом сыграет
(`PlayerController` использует `nextTrackChangeFrom`/`nextIndexFrom`), то есть показанное совпадает
с воспроизводимым. Исключённые треки (`_PLAYBACK_EXCLUSION`) `nextIndexFrom` пропускает сам.

## Задача 6 (TASKS_6.md): страница Up Next (шаг 1–3, локально не собрано)

Новый файл `src/upnextwidget.h/.cpp` (класс `UpNextWidget`, `FyWidget`), добавлен в `SOURCES`
в `CMakeLists.txt`. Подключён в `georgiaplugin.cpp` (аргумент конструктора `MainPanelWidget`) и в
`mainpanelwidget.h/.cpp` (поле `m_upNext`). В компактном режиме страница «Up Next» заменяет
`PlaylistWidget` на полноэкранной странице; в обычном режиме `PlaylistWidget` жив и работает как
раньше. Кнопка в верхней панели — та же кнопка в слоте `Biography`; её подпись осталась
прежней, `Playlist` (правка после отчёта: человек попросил оставить старое название), поэтому
`topmenuwidget.cpp` остался на `PlaylistKey`, и `openMenu` по-прежнему ловит `"Playlist"_L1`;
меняется только то, что страница за кнопкой — `UpNextWidget`, а не `PlaylistWidget`. При
выключенном компактном режиме возвращается `Biography`.
`GeorgiaTheme::playlistShown()/setPlaylistShown()` не переименованы (как разрешено заданием),
у них и у `m_playlistShown`/`m_sidePanel` добавлен комментарий, что в компактном режиме это
страница Up Next.

**Данные.** `UpNextWidget::rebuild()` (вызывается лениво при отрисовке/наведении/двойном клике,
постановка в очередь через `requestRebuild()`):
- текущий трек — `m_theme->track()`/`isPlaying()`, рисуется отдельной акцентной строкой;
- ручная очередь — `player->playbackQueue()`: в `QueueAsPlaybackSource` берутся треки **после
  курсора** (`currentIndex()+1`) — сыгранные остаются в очереди до курсора; в
  `PlaylistWithOverrides` стартующий трек из очереди удаляется, поэтому берутся все её треки.
  Строки помечаются словом `Queue`; если очередь — источник воспроизведения, список на ней и
  кончается (после очереди fooyin плейлист не продолжает);
- `RepeatTrack` → сообщение `Repeat track is on`; `Random` → сообщение, что следующий трек
  выбирается случайно; `RepeatAlbum | ShuffleTracks` → сообщение про shuffle внутри альбома
  (там действительно случайный выбор в момент перехода);
- дальше по списку: шаг за шагом `playlist->nextIndexFrom(index, 1, mode)` от индекса текущего
  трека (ровно так же, как `PlaybackOrderNavigator::advancePlaybackRelativeTrack` идёт по одному
  треку; весь список не копируется, максимум `MaxUpcoming = 50`). Текущий трек и уже показанные
  пропускаются: перебор останавливается, когда `nextIndexFrom` снова приходит к уже виденному
  индексу (конец перестановки при shuffle без повтора, полный оборот повтора списка, оборот внутри
  альбома при `RepeatAlbum`). Так каждый оставшийся трек показан один раз, в порядке
  воспроизведения. Плейлист — `currentPlaylistTrack().playlistId` → `playlistById`, иначе
  `activePlaylist()`. Для трека из очереди ссылка на плейлист учитывается только при включённом
  `Settings::Core::FollowPlaybackQueue` (так же решает и `PlayerController`); выключенная настройка
  означает: очередь идёт, потом продолжается активный плейлист.
- Пейнт: фон `m_theme->backdrop()->paint(p, this)`, заголовок `UP NEXT` с
  `QFont::AbsoluteSpacing 2`, цвет `Glass::mutedText()`, текущий трек — `Glass::rowAccent(accent)`
  с боковой полосой accent и подписью `Now playing`, строки по 52 логических px: `+1, +2, ...`
  приглушённым, название 16 светлым, артист 13 приглушённым, справа длительность; наведение
  `Glass::hover()`; без разделителей и без обложек; пусто — по центру `Nothing up next`;
  прокрутка колесом и тонкий ползунок `Glass::scrollbar()`; двойной клик — `changeCurrentIndex` +
  `startPlayback(playlist)` (как `PlaylistWidget::playIndex`), для строки очереди — `playQueueItem`.
- Сигналы: `GeorgiaTheme::trackChanged/compactModeChanged`, `Backdrop::changed`,
  `PlayerController::playStateChanged/playModeChanged/playbackQueueModeChanged/trackQueueChanged/
  tracksQueued/tracksDequeued/trackIndexesDequeued`, `PlaylistHandler` (tracksAdded/Removed/Patched/
  Changed/Updated, playlistUpdated/Removed/Added, activePlaylistChanged, playlistsPopulated).
  Перестройка отложена до кадра, поэтому пачка сигналов не даёт N пересчётов.

**Проверка include (обязательная по TASKS_6.md).** Классы, использованные как полный тип, и их
заголовки в `upnextwidget.cpp`: `Backdrop` (`paint`, `changed`) — `"backdropwidget.h"`;
`Glass` — `"glassstyle.h"`; `GeorgiaTheme` — `"georgiatheme.h"`; `Playlist`, `PlaylistTrack` —
`<core/playlist/playlist.h>`; `PlaylistHandler`, сигналы — `<core/playlist/playlisthandler.h>`;
`PlayerController`, `Player::PlayState` — `<core/player/playercontroller.h>`; `PlaybackQueue`,
`PlaybackQueueItem`, `PlaybackQueueMode` — `<core/player/playbackqueue.h>`; `Track` —
`<core/track.h>` через `upnextwidget.h`; `QColor`, `QEvent`, `QFont`, `QFontMetricsF`, `QMouseEvent`,
`QPaintEvent`, `QPainter`, `QRectF`, `QResizeEvent`, `QShowEvent`, `QString`,
`QWheelEvent`, `QChar` (через QString) — подключены явно; `Settings::Core::FollowPlaybackQueue` —
`<core/coresettings.h>` и `<utils/settings/settingsmanager.h>` (вызов `m_theme->settings()->value<...>()`). В `upnextwidget.h`: `Track`,
`FyWidget`, `QPointF`, `QString`, `cstdint`, `vector` — явно; `QMouseEvent/QPaintEvent/QResizeEvent/
QShowEvent/QWheelEvent/QEvent` — forward-объявлений достаточно (только указатели в объявлениях).
`QAbstractAnimation` не используется. `TASKS_6.md` — в `CMakeLists.txt` новых `.cpp` больше нет.
`std::clamp/max/floor` — `<algorithm>`, `<cmath>`; `uint64_t` — `<cstdint>`.
API не выдумывался: `Playlist::nextIndexFrom/playlistTrack/changeCurrentIndex/currentTrackIndex/
trackCount`, `PlaylistHandler::activePlaylist/playlistById`, `PlayerController` (`currentPlaylistTrack`,
`playbackQueue`, `playbackQueueMode`, `currentIsQueueTrack`, `playMode`, `startPlayback`,
`playQueueItem`), `PlaybackQueue` (`empty/items/trackCount/item/currentIndex`), сигналы — все
найдены в заголовках v0.15.1 и в существующем коде.

**Другие правки для подключения:** `mainpanelwidget.h/.cpp` (аргумент и поле `m_upNext`,
`updatePanels`/`resizeEvent`: `playlistPage` скрывает `PlaylistWidget` и показывает
`UpNextWidget`, который занимает `rect()`); `mainpanelwidget.cpp` include `"upnextwidget.h"` —
тип используется как полный (`setParent`, `setVisible`, `setGeometry`), поэтому нужен;
`georgiaplugin.cpp` include `"upnextwidget.h"` + создание; `topmenuwidget.cpp/.h` — только
комментарии (подпись и ключ `Playlist` не менялись); `georgiatheme.cpp/.h` — только комментарии;
`CMakeLists.txt` — два файла в SOURCES.

**Что НЕ проверено.**
- Компиляция и линковка не запускались ни локально (правило 2), ни на GitHub.
- Визуально не проверено: как выглядит страница в реальном окне, длинные названия/артисты,
  читаемость на светлых обложках; не перекрывает ли акцентная строка заголовок при малой высоте.
- Не проверено, что `QString` с `u"+%1"_s` и `QFont::AbsoluteSpacing` компилируются в этой
  конфигурации (в коде проекта уже используется `QFont::AbsoluteSpacing` в detailswidget.cpp;
  `arg` с `QChar` — в playlistwidget.cpp).
- Не проверено, что ленивая перестройка в `paintEvent()` не даёт мерцания при смене трека и что
  `update()` из сигнала `Backdrop::changed` не перестраивает список слишком часто (перестройка
  идёт только при `m_pendingRebuild`, то есть максимум раз на кадр).
- Не проверено, что кнопка `Playlist` действительно показывает `UpNextWidget` (видимость
  `playlistPage` в `updatePanels` переключается по `playlistShown()`), и что в широком режиме
  ничего не сломалось (там остаётся `PlaylistWidget`).
- Не проверено, что при `QueueAsPlaybackSource` ручная очередь показывается верно: fooyin
  оставляет сыгранные треки перед курсором, мы их исключаем, но на живой очереди не смотрелось.
- Не проверено, что при `Random` (режим) на странице нет списка, а при `ShuffleTracks` порядок
  действительно совпадает с порядком `nextTrackChangeFrom`/`nextIndexFrom` на живой библиотеке;
  логика сверена по исходникам playlist.cpp (`m_trackShuffleOrder`, `getNextIndexFrom`) и
  playbackordernavigator.cpp.
- `repeat track` в комбинации с непустой очередью: сообщение появляется после строк очереди (в
  очередь треки сыграют раньше), это соответствует правилу «очередь первой», но визуально не
  проверялось.

## Правки после сборки (запрос человека): «Playlist», без заголовка, обложки в строках

Сборка коммита `231b7a2` (`Playlist`) на GitHub — **зелёная** (запуск №28, id `53135160678`),
то есть версия с `UpNextWidget` и старым заголовком `UP NEXT` компилируется. Правки ниже внесены
после неё и **не собирались** ни локально, ни на GitHub.

1. **Название вкладки — `Playlist`.** Уже сделано в коммите `231b7a2` (константа `PlaylistKey`,
   подпись и ключ `Playlist`, `openMenu` по `PlaylistKey`); в этой правке не менялось.
2. **Заголовок `UP NEXT` удалён.** Из `upnextwidget.cpp::paintEvent` убран весь блок заголовка
   (шрифт с `AbsoluteSpacing`, отрисовка `UP NEXT`). Из `rowsTop()` убраны высота заголовка и
   отступ под ним: верх страницы теперь `scale(20)`, а строки начинаются сразу под карточкой
   `Now playing` (`20 + 76 + 12`), без пустого места. Карточка `Now playing` не тронута: та же
   высота 76, те же тексты и цвета; изменилась только её `npTop` — с `headingY + headingH + 12`
   на `margin` (то есть она поднялась к верхней панели на обычный отступ). Пустой список
   («Nothing up next») по-прежнему центрируется в своей области.
3. **Обложки вместо `+1, +2, ...`.** В строке слева теперь квадрат `scale(40)` (высота строки 52,
   то есть примерно две строки текста), скругление `scale(5)`, между обложкой и текстом
   `scale(14)`. Текстовая колонка начинается на `margin + 40 + 14`, длительность и метка `Queue`
   на месте; при отсутствии обложки рисуется серая заглушка `QColor{120, 124, 130}` того же
   размера — текст не смещается. Сверху тонкая рамка `Glass::line()`.
   Загрузка: новый `CoverProvider* m_coverProvider` в `UpNextWidget` (создаётся в конструкторе из
   `CoverRepository` — тем же путём, что `PlaylistWidget`/`LibraryWidget`/`ExplorerWidget`),
   `setUsePlaceholder(false)`, кэш `QHash<QString, QPixmap> m_covers` по ключу
   `track.albumHash() + track.directory()`, множество запросов `m_coverRequests`; в
   `trackCover(const Track&)` — `trackCoverThumbnailAsync(track, QSize)` (асинхронно, как в
   `PlaylistWidget::groupCover`), результат масштабируется по длинной стороне
   (`KeepAspectRatioByExpanding`) один раз и кладётся в кэш, при отрисовке — центральный кроп.
   Сигнал `CoverProvider::coverAdded` сбрасывает кэш и перерисовывает. В конструктор добавлен
   аргумент `CoverRepository*`, поэтому изменён вызов в `georgiaplugin.cpp`:
   `new UpNextWidget(m_theme, m_playlistHandler, ctx.coverRepository)`.
   `QPixmap`/`QHash`/`QSet`/`QPainterPath`/`QPen`/`QSize` — явные include в `.h`/`.cpp`.
   Полный `CoverRepository` в `.cpp` не нужен, тип только передаётся в `CoverProvider`.

**Что НЕ проверено (эта правка).**
- Компиляция и линковка: локального набора инструментов на компьютере нет (cmake, MSVC/clang,
  Qt-заголовки, fooyin SDK не найдены), поэтому проверить сборку здесь невозможно; по правилу 2
  AGENT_GUIDE локальная сборка запрещена. Проверить может GitHub Actions после Commit/Push.
- Визуально: как выглядят обложки 40 px, заглушка и рамка на тёмном фоне; что карточка «Now
  playing» действительно стоит у верхней панели без лишнего зазора; не слишком ли узкой стала
  текстовая колонка на окне 480–720 px (ширина 40+14 и 54+12 под `Queue`/длительность).
- Не проверено, что `Track::albumHash()` и `Track::directory()` дают стабильный ключ для одного
  альбома в этом контексте (в `LibraryWidget::albumCover` используется тот же ключ, в
  `PlaylistWidget` — групповой `groupKey`; расхождение возможно только если трек без альбома).
- Не проверено, что `QFuture<QPixmap>::then(this, ...)` в этом файле безопасен после скрытия
  страницы (контекст `this`, как и в остальных виджетах; объект живёт всё время работы плагина).

**Попытка собрать после этих правок.** На компьютере человека нет набора инструментов для сборки
плагина: `cmake`, `ninja`, `cl`/`clang-cl`, заголовков Qt и fooyin SDK не найдено (проверено
поиском по `C:/D:/E:`; в `D:\Program Files\fooyin` только бинарники и шрифты, SDK нет). Поставить
их нельзя (правило 1 AGENT_GUIDE), а локальная сборка запрещена (правило 2). Единственный
рабочий способ проверить компиляцию — Commit/Push и GitHub Actions (задача `windows-x64`), как и
раньше. Попытка `git push --dry-run` из песочницы не прошла: у git нет сохранённых учётных данных
(`could not read Username for 'https://github.com'`), эскалация доступа запрошена и отклонена.
Поэтому сборка после этой правки **не проверена**; зелёной подтверждена только версия из коммита
`231b7a2` (запуск №28).





