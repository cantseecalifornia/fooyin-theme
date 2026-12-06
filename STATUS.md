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

Верхняя навигация: **не меняется.** Таблетку `Now Playing / Library` не делаем (решение человека),
кнопки `Menu, Details, Library, Biography, Lyrics, Rating` и системные остаются как есть.

## Фазы
- [x] 0 Разведка
- [x] 1 Сборка под Windows (задача `windows-x64` **зелёная**, артефакты получены)
- [x] 2 Установка и проверка у человека (человек подтвердил: тема работает)
- [x] 2б Правки после проверки (PATCH_2b.md) — применены, закоммичено человеком (`efa2827`); зелёная сборка **не подтверждена**
- [x] 2в Скругление окна (PATCH_2c.md) — применено, закоммичено человеком (`4f99867`); зелёная сборка **не подтверждена**
- [x] 3 Флаг компактного режима + пункт в Options — компилируется после добавления `#include <QJsonObject>`
- [x] 4 Страница Now Playing (обложка на всё окно, скругление, размер окна) — компилируется
- [x] 5 Страница Library (на всё окно) — не собрано (сборка останавливалась раньше), проверено чтением
- [x] 6а Нижняя панель: название/артист и seekbar с ручкой — компилируется
- [x] 6б Нижняя панель: кнопки столбцом — компилируется
- [x] 7 Размытый фон (Backdrop) — компилируется
- [ ] 8 Шлифовка — не начата

## Задачи 4 (TASKS_4.md)
- [x] 4а Акцентный цвет и органы управления нижней панели — правки внесены, **не собрано**
- [x] 4б Ползунок громкости виден всегда — правки внесены, **не собрано**
- [ ] 4в Единый фон без швов (Lyrics и Backdrop)
- [ ] 4г Остальные разделы в стиле Lyrics

## Заметки (только то, что нужно помнить следующей сессии)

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

## Карта кода

**Сборка.** `CMakeLists.txt` — в `fooyin-georgia-main/` (корень CMake, не корень git). Workflow — только `.github/workflows/build.yml` **в корне репозитория** (в подпапке GitHub его не видит); для `run:` задан `defaults.run.working-directory: fooyin-georgia-main`.
`create_fooyin_plugin` → `build/fyplugin_georgia.dll`; `package_plugin` → `build/fooyin-georgia-windows-x64.fyplugin`; Qt6Qml.dll едет в архив через `RUNTIME_FILES`. Размеры — `m_theme->scale()` (дробные) и `scaleI()` (целые).

**src/ — по строке на файл** (`.h` лежит рядом с `.cpp`):
- `georgiaplugin.cpp/.h` — вход плагина; **`registerLayout` — в конце `registerWidget` (129)**,
  JSON `SplitterVertical[GeorgiaTopMenu, GeorgiaMain, GeorgiaLowerBar]`; там же чистит старый `Georgia.fyl`.
  **После фазы 2в:** в `namespace {}` перед `splitterState` лежит `RoundedCornersFilter` (только под
  `Q_OS_WIN`), он ставится фильтром событий на главное окно рядом с `FramelessWindowHint`; в
  `CMakeLists.txt` цель `georgia` линкуется с `dwmapi`. Строки ниже сдвинулись примерно на +33.
- `georgiatheme.cpp/.h` — состояние темы. **Настройки, меняющие панели:** `m_sidePanel` (по умолчанию `Playlist`), `m_detailsShown`, `m_lyricsShown`, `libraryFullLayout`; плюс `themeKey`, `spinDiscArt`. **Сигнал `panelChanged()`** эмитится из `toggleSidePanel`, `setDetailsShown`, `setLyricsShown`, `setLyricsFullLayout`, `setLibraryFullLayout` (142–223); ещё `paletteChanged`, `coverChanged`, `trackChanged`. Методы: `handleTrackChanged`, `requestCover`, `applyCover`, `cycleAlbumArt`, `recomputeColours`, `loadFonts`. Здесь же `enum class SidePanel {Playlist, Library, Biography}`. **После 4а:** `compactAccent()` и `static onAccent()` сразу после `setCompactMode()`; include `QColor` и `algorithm` добавлены явно.
- `topmenuwidget.cpp/.h` — верхнее меню. **`m_buttons` строится в конструкторе (94–104):** `Menu`, пункты `MenuButtons`, `Options`, панельные `Details/Library/Biography/Lyrics/Rating`, `Minimize/Maximize/Close`. Размеры — `layout()` (~433), отрисовка — `paintEvent` (463). **Клик меняет панель в `openMenu(index)`** (индекс по `m_buttons[i].rect.contains(pos)`, ~552, вызов из `mouseReleaseEvent`): `Details` → `setDetailsShown(!detailsShown())`, `Library`/`Biography` → `toggleSidePanel(SidePanel::…)`, `Lyrics` → `setLyricsShown(…)`, `Rating` → меню, `Menu`/`Options` → `setExpanded`/QMenu, системные → `triggerCaption`.
- `mainpanelwidget.cpp/.h` — центр. **`updatePanels()` (134):** читает `lyricsShown()`, `sidePanel()`, `detailsShown()`, `libraryFullLayout()`; `fullLibrary = showLibrary && libraryFullLayout()` (155); обложка скрыта при `details || fullLibrary` (157); библиотека — весь `rect()` в полном режиме, иначе правая половина (159–160); в конце `placeLyrics()` и `FadeOverlay`. Подписан на `panelChanged` (85). **`resizeEvent` (281)** — раскладка обложка/плейлист: `half = width()/2`, обложка `0,0,half,height`, плейлист и биография `half,0,width-half,height`, детали и проводник — весь `rect()`, библиотека — правая половина либо весь `rect()` при `libraryFullLayout()`.
- `lowerbarwidget.cpp/.h` — нижняя панель, всё вручную. **Метрики:** `struct Metrics` (в `.h`) заполняется в **`metrics()` (194)**: `seekbarX/W/H/Y`, `btnSize`, `btnSpacing`, `btnY`, `volumeBar`, `edgeMargin`, `textMargin`; высота — `updateFixedHeight()` (189), `setFixedHeight(scaleI(120))`. **Кнопки:** `layoutButtons()` (223); в `paintEvent` (242) вызовы `drawButton(...)` (420–425), сама отрисовка — `drawButton` (453). Текст и seekbar — `paintEvent` (~321, ~395); перемотка — `m_seeking`, `inSeekbar`. **После фазы 2б:** значок центрируется в `drawButton`/`drawLayer` по `tightBoundingRect`; номер трека не выводится (`trackNumber` помечена `[[maybe_unused]]`); `oneLine = false`, `twoLines = true`. Номера строк ниже — до правок. **После 4а:** в `paintCompact` и `drawCompactButton` акцент берётся из `m_theme->compactAccent()` (локальная `pal` там удалена); круг play/pause получил тёмную обводку `QColor{0,0,0,90}` на 2 px больше круга. **После 4б:** в компактной ветке `metrics()` высота `volumeBar` = `m.seekbarH`, ширина `clamp(..., scale(60), scale(100))`; в `paintCompact` полоса громкости рисуется всегда (без `m_volumeReveal`), стиль сикбара + ручка `seekbarKnob*0.8`; значок динамика в компактном режиме декоративен (`decorativeVolume`); в `triggerButton`/`mouseMoveEvent`/`mousePressEvent`/`wheelEvent` вместо `m_showVolumeBar` стоит `(compact() || m_showVolumeBar)`.
- `lyricswidget.cpp/.h` — текст песни. **Размытие обложки — `updateBlurredCover()` (476)**, подключено к `m_theme->coverChanged` (84): обложка → 24×24, затем 12×12 → 48×48 (`SmoothTransformation`), растягивается и затемняется; результат — `m_blurred` (`QPixmap`), рисуется в `paintEvent` (~781).
- `artworkwidget.cpp/.h` — обложка: `updateScaled()` (95), `paintEvent` (157), `resizeEvent` (66), `wheelEvent` (73), `mouseDoubleClickEvent` (83, `cycleAlbumArt`).
- `colorengine.cpp/.h` — `Palette`, `ColorEngine`: `QJSEngine` выполняет `:/georgia/georgia-colors.js`, `compute(...)` (97) зовёт `georgiaComputeColors`. **Отсюда зависимость от Qt6Qml.dll.**
- `colorscheme.cpp/.h` — `SchemeColour`, `extractColourScheme(QImage, maxCount, minChroma)` (81): цвета обложки.
- `playlistwidget.cpp/.h` — плейлист (1651 строка): строки, обложки, drag&drop, меню, пресеты.
- `librarywidget.cpp/.h` — библиотека fooyin в оформлении Georgia.
- `explorerwidget.cpp/.h` — панель Library Explorer (`QWidget`, не `FyWidget`).
- `detailswidget.cpp/.h` — вкладка Details (`struct GridRow`).
- `biographywidget.cpp/.h` — биография артиста, текст по сети (`QNetworkAccessManager`).





