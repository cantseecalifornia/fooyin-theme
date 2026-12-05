# STATUS

Версия fooyin у пользователя: 0.15.1, обычный установщик (.exe). Подтверждено человеком.
Официальная сборка для Windows — `fooyin-0.15.1-windows-x64.exe`
(https://github.com/fooyin/fooyin/releases/tag/v0.15.1).

Тег SDK / имя файла SDK для Windows: тег `v0.15.1`; файл `fooyin-sdk-0.15.1-windows-x64-msvc-qt6.12.zip`.
  5 760 670 байт, sha256 `6ba0d11c2f5bd53c2908e02704ff6e58d89c036689cb8bb6aa9f65524b469805`.
  В фазе 1 это подтверждено повторно через GitHub API (`releases/tags/v0.15.1` → `assets`): имя,
  размер и sha256 совпали с записанными в фазе 0. Имя и хеш зашиты в
  `fooyin-georgia-main/.github/fooyin-sdk.env` (`FOOYIN_SDK_WINDOWS`, `FOOYIN_SDK_WINDOWS_SHA256`),
  поэтому сборка не зависит от `gh`/`jq` и ловит битую закачку.

Версия Qt (из sdk-manifest.json): 6.12 — выведено двумя независимыми способами, сам `sdk-manifest.json`
  не читался (скачивание запрещено человеком):
  1) имя ассета: `...-qt6.12.zip`;
  2) `cmake/FooyinPackaging.cmake` формирует имя SDK как `qt${Qt6Core_VERSION_MAJOR}.${Qt6Core_VERSION_MINOR}`,
     а CI fooyin (`build-windows.yml`, тег v0.15.1) задаёт `QT_VERSION: '6.12.0'` — то есть 6.12.0.
  В фазе 1 подтверждено ещё раз: `win64_msvc2022_64` для 6.12 — реальный каталог Qt
  (`.../desktop/qt6_6120/qt6_6120_msvc2022_64/Updates.xml`), и внутри базового пакета
  `qt.qt6.6120.win64_msvc2022_64` лежит `qtdeclarative-...7z` (это и есть Qt6Qml).

Компилятор: MSVC (Visual Studio 2022), архитектура x64. Архитектура Qt для CI: `win64_msvc2022_64`.
  Подтверждено: `build-windows.yml` (matrix `win64_msvc2022_64` + `setup-msvc-dev`), имя SDK содержит `msvc`.

Ответ про плейлист (куда деть очередь): пока нет ответа (спросить в начале фазы 5).

## Фазы
- [x] 0 Разведка
- [x] 1 Сборка под Windows (правки внесены, **сборка ещё не запускалась**)
- [ ] 2 Установка и проверка у человека
- [ ] 3 Флаг компактного режима + верхняя панель
- [ ] 4 Страница Player
- [ ] 5 Страница Library
- [ ] 6а Нижняя панель: текст и seekbar
- [ ] 6б Нижняя панель: кнопки
- [ ] 7 Размытый фон
- [ ] 8 Шлифовка

## Заметки (только то, что нужно помнить следующей сессии)

### ГЛАВНОЕ открытие фазы 1: сборка не запускалась НИКОГДА
GitHub читает workflow только из `.github/workflows/` **в корне репозитория**. В этом репозитории
workflow лежали в `fooyin-georgia-main/.github/workflows/`, то есть GitHub их не видел вообще:
у репозитория `actions/runs` = 0 запусков (проверено через API). Поэтому «красных сборок» не было —
не было ни одной. Это и была настоящая причина, а не ошибки компиляции.
Исправлено: оба workflow перенесены в корень (`git mv`, история сохранена).

Исходники плагина при этом остаются в `fooyin-georgia-main/`, поэтому в обоих workflow добавлено
`defaults.run.working-directory: fooyin-georgia-main` — так все `run:`-шаги выполняются там же, где
и раньше, и команды не нужно переписывать. Пути у `uses:`-шагов (upload-artifact) по-прежнему
считаются от корня репозитория — поэтому там указано `fooyin-georgia-main/dist/` и т.п.

### Что изменено в фазе 1 (5 файлов)
- `.github/workflows/build.yml` — перенесён в корень и добавлена задача `windows-x64`.
  Сама задача `linux-x64` не менялась; поправлен только путь у upload-artifact. Файлы
  `fooyin-georgia-main/.github/scripts/setup-build.sh` и `fooyin-georgia-main/.github/fooyin-sdk.env`
  остались на месте и читаются через `working-directory`, так что второй копии нет.
  У задачи `windows-x64` в конце обязательный `upload-artifact` с `if: always()`, чтобы логи
  (configure.log, build.log, dist/) загружались и при падении.
- `.github/workflows/fooyin-watch.yml` — перенесён в корень, добавлен тот же `working-directory`.
- `fooyin-georgia-main/.github/fooyin-sdk.env` — добавлены `FOOYIN_SDK_WINDOWS` и
  `FOOYIN_SDK_WINDOWS_SHA256`. Существующие `FOOYIN_TAG` / `FOOYIN_SDK` не тронуты.
- `fooyin-georgia-main/CMakeLists.txt` — в конец добавлен блок из приложения Б как есть:
  `/utf-8` для MSVC и `NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES` для WIN32.
- `fooyin-georgia-main/src/georgiatheme.cpp` — в `loadFonts()` третьей папкой добавлен
  `QCoreApplication::applicationDirPath() + u"/georgia/fonts"_s` (portable fooyin) и явный
  `#include <QCoreApplication>`. Больше в файле ничего не менялось.

### Как устроена задача windows-x64
- Раннер `windows-2022` (fooyin для x64 тоже использует windows-latest/2022).
- SDK: имя и хеш берутся из `fooyin-sdk.env`, качается `curl.exe` с `--fail --retry 3`,
  sha256 сверяется с пиннутым, распаковка `Expand-Archive`. Префикс для CMake — папка,
  где реально лежит `sdk-manifest.json` (найдена через `Get-ChildItem -Recurse`).
- Qt ставит `jurplel/install-qt-action@v4`, версия берётся **из `qt_version` в sdk-manifest.json**,
  а не зашита руками, `arch: win64_msvc2022_64`, `archives: qtbase qtdeclarative`.
- Окружение MSVC — `TheMrMilchmann/setup-msvc-dev@v4` (`arch: amd64`), ровно как в CI fooyin.
- Конфигурация — по `SDK.md` fooyin: `-DCMAKE_PREFIX_PATH="<sdk>;<qt>"` **и** `-DQt6_DIR=<qt>/lib/cmake/Qt6`.
- Сборка: `-G Ninja -DCMAKE_BUILD_TYPE=Release`, затем `cmake --build build --target package_plugin`.
- В артефакты попадают `fooyin-georgia-windows-x64.fyplugin`,
  `fyplugin_georgia-windows-x64.dll`, `build-info.json`, `SHA256SUMS` и логи.

### Две ловушки, которые чуть не сломали сборку (проверено по исходникам, не по памяти)
1. **Qt6Qml.** Плагин линкует `Qt6::Qml`, а `install-qt-action` по умолчанию ставит все архивы
   `qtbase`, и `qtdeclarative` в них **не входит**. Проверено на реальном `Updates.xml`
   для 6.12.0: `qtdeclarative` входит в базовый пакет `qt.qt6.6120.win64_msvc2022_64`.
   Поэтому `archives: qtbase qtdeclarative` (а не `qtbase qtsvg qttools`, как у fooyin).
2. **Совместимость aqtinstall.** У Qt 6.11+ на Windows другой расклад каталогов
   (`.../desktop/qt6_6120/qt6_6120_msvc2022_64/...`). Последний **релиз** `aqtinstall` — 3.3.0
   (2 июня 2025), он этого расклада не знает; поддержку добавил только коммит
   `8c3695d4a4e1ceabf6a74dc6c79681656dc6b74b` («Support Qt 6.11+ for Windows x64»).
   Именно его пиннит CI самого fooyin. Поэтому в задаче задан `aqtsource` с этим коммитом.
   Без этого шаг установки Qt падает с «The packages ... were not found».

### Имя артефакта (совпадает с заданием)
`fooyin-georgia-windows-x64.fyplugin`. Так его собирает `create_fooyin_plugin_bundle`
(`bundle_platform` = `windows-x64`). Шаг «Collect release files» **проверяет** это имя и падает,
если оно вдруг станет другим, — чтобы не отдать человеку файл с неправильным именем молча.

### Что НЕ проверено (важно для следующей сессии)
- **Сборка не запускалась ни разу.** Ни одна строка из задачи `windows-x64` не проверена
  в реальном запуске. Всё выше — результат чтения исходников, `SDK.md`, `Updates.xml` и
  workflow-файлов fooyin, а не проверенный результат.
- Соберётся ли проект под MSVC без правок кода (фаза 1 это и выясняет). Вероятные места:
  `#include <random>`, `<algorithm>`, `<numeric>`, `<cmath>` (см. приложение Б).
- Точная patch-версия Qt и компилятор из `sdk-manifest.json` (файл не читался — скачивание
  запрещено). 6.12.0 выведено косвенно, но подтверждено структурой репозитория Qt.
- Сработает ли `aqtsource` с закреплённым коммитом (нужен доступ к github.com при запуске).
- Локальная сборка не запускалась и запрещена (правило 2). Ничего не устанавливалось
  и не скачивалось на компьютер человека (правило 1).
