# PATCH_2c: скругление углов окна плеера (Windows 11)

Для агента. Применяй замены **дословно**, ничего не исследуй и не меняй сверх написанного. Если фрагмент "Было" не найден в файле (допустимы отличия только в пробелах), остановись и напиши человеку, какой именно фрагмент не совпал.

Сборку локально не запускай. После замен: обнови `STATUS.md` (отметь фазу 2в), дай отчёт по формату из AGENT_GUIDE.md и скажи человеку сделать Commit и Push (сообщение: "Phase 2c: rounded window corners").

Идея: плагин делает главное окно безрамочным, и Windows 11 оставляет ему квадратные углы. Просим DWM (системный менеджер окон) скруглить их. На Windows 10 вызов ничего не делает, и углы остаются квадратными. Радиус скругления задаёт Windows, мы его не меняем.

---

## Правка 1. Файл `src/georgiaplugin.cpp`, начало файла

Включения и вспомогательный класс. Окно в момент этого кода ещё не показано, поэтому скругление включается по событию показа окна (иначе принудительное создание системного окна раньше времени может нарушить настройку флагов).

**Было:**
```cpp
#include <QSplitter>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace {
```

**Стало:**
```cpp
#include <QEvent>
#include <QSplitter>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#endif

using namespace Qt::StringLiterals;

namespace {
#ifdef Q_OS_WIN
// Windows 11: ask DWM to round the corners of the frameless main window (ignored on Windows 10).
class RoundedCornersFilter : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if(event->type() == QEvent::Show) {
            if(auto* widget = qobject_cast<QWidget*>(watched); widget && widget->isWindow()) {
                const auto hwnd              = reinterpret_cast<HWND>(widget->winId());
                const DWORD cornerPreference = 2; // DWMWCP_ROUND
                DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &cornerPreference,
                                      sizeof(cornerPreference));
            }
        }
        return QObject::eventFilter(watched, event);
    }
};
#endif

```

После вставленного блока файл продолжается прежней функцией `QString splitterState(...)`, её не трогай. Числа 33 и 2 записаны явно, чтобы не зависеть от версии заголовков Windows SDK.

---

## Правка 2. Тот же файл, функция `GeorgiaPlugin::initialise`

**Было:**
```cpp
                mainWindow->setWindowFlag(Qt::FramelessWindowHint, true);
```

**Стало:**
```cpp
                mainWindow->setWindowFlag(Qt::FramelessWindowHint, true);
#ifdef Q_OS_WIN
                mainWindow->installEventFilter(new RoundedCornersFilter(mainWindow));
#endif
```

---

## Правка 3. Файл `CMakeLists.txt`

Нужно подключить системную библиотеку `dwmapi` для Windows. В файле после фазы 1 уже есть блок `if(WIN32) ... endif()` с `target_compile_definitions(georgia ...)`.

**Было** (внутри этого блока; если блока нет, создай его после `create_fooyin_plugin(...)`):
```cmake
if(WIN32)
    target_compile_definitions(georgia PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
endif()
```

**Стало:**
```cmake
if(WIN32)
    target_compile_definitions(georgia PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
    target_link_libraries(georgia PRIVATE dwmapi)
endif()
```

Если у блока другой вид, добавь только строку `target_link_libraries(georgia PRIVATE dwmapi)` внутрь существующего `if(WIN32)`, остальное оставь как есть. Если при сборке будет ошибка про смешение форм `target_link_libraries` (с ключевым словом и без), напиши человеку и покажи точный текст ошибки, сам не придумывай обходы.

---

## Проверка после сборки (для человека)

1. Установите новый `.fyplugin` поверх старого и полностью перезапустите fooyin (не из трея, а закрыв процесс).
2. Углы окна плеера должны стать скруглёнными (на Windows 11 радиус задаёт система, около 8 px).
3. Если углы остались квадратными, пришлите скриншот: возможно, этот тип безрамочного окна игнорирует системный параметр, и тогда придётся выбирать другой способ.
4. Проверьте, что окно по-прежнему перетаскивается за верхнюю панель, меняет размер за края и разворачивается кнопкой.
