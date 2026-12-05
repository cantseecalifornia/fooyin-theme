#include "colorengine.h"

#include <QFile>
#include <QJSValueIterator>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(GEORGIA_COLORS, "fy.georgia.colors")

using namespace Qt::StringLiterals;

namespace {
QLoggingCategory::CategoryFilter previousFilter{nullptr};

// QJSEngine's compiler lints the (large, sloppy-mode) Georgia sources; silence that noise only.
void filterQmlLint(QLoggingCategory* category)
{
    if(previousFilter) {
        previousFilter(category);
    }
    if(qstrcmp(category->categoryName(), "qt.qml.usedbeforedeclared") == 0) {
        category->setEnabled(QtWarningMsg, false);
        category->setEnabled(QtInfoMsg, false);
    }
}

QColor fromGdi(double value)
{
    const auto v = static_cast<uint32_t>(static_cast<int64_t>(value));
    return QColor::fromRgba(v);
}

void copyColours(const QJSValue& obj, QHash<QString, QColor>& out)
{
    QJSValueIterator it{obj};
    while(it.hasNext()) {
        it.next();
        const QJSValue v = it.value();
        // Colours are GDI ARGB ints; skip scalar metrics like colLuminance/imgBrightness.
        const QString name = it.name();
        if(v.isNumber() && !name.startsWith("col"_L1) && !name.startsWith("img"_L1)) {
            out.insert(name, fromGdi(v.toNumber()));
        }
    }
}
} // namespace

namespace Fooyin::Georgia {
ColorEngine::ColorEngine()
    : m_engine{std::make_unique<QJSEngine>()}
{
    static const bool filterInstalled = [] {
        previousFilter = QLoggingCategory::installFilter(filterQmlLint);
        return true;
    }();
    Q_UNUSED(filterInstalled)

    QFile file{u":/georgia/georgia-colors.js"_s};
    if(!file.open(QIODevice::ReadOnly)) {
        m_error = u"Embedded colour engine missing"_s;
        return;
    }
    const QJSValue result = m_engine->evaluate(QString::fromUtf8(file.readAll()), u"georgia-colors.js"_s);
    if(result.isError()) {
        m_error = u"line %1: %2"_s.arg(result.property(u"lineNumber"_s).toInt()).arg(result.toString());
        qCWarning(GEORGIA_COLORS) << "Failed to load colour engine:" << m_error;
        return;
    }
    m_compute = m_engine->globalObject().property(u"georgiaComputeColors"_s);
    if(!m_compute.isCallable()) {
        m_error = u"georgiaComputeColors not found"_s;
    }
}

bool ColorEngine::isValid() const
{
    return m_error.isEmpty();
}

QString ColorEngine::errorString() const
{
    return m_error;
}

Palette ColorEngine::compute(const std::vector<SchemeColour>& scheme, bool playing, const QVariantMap& settings)
{
    Palette palette;
    if(!isValid()) {
        return palette;
    }

    QJSValue arr = m_engine->newArray(static_cast<uint>(scheme.size()));
    for(uint i{0}; const auto& c : scheme) {
        QJSValue entry = m_engine->newObject();
        entry.setProperty(u"col"_s, static_cast<int>(static_cast<int32_t>(c.colour | 0xFF000000)));
        entry.setProperty(u"freq"_s, c.frequency);
        arr.setProperty(i++, entry);
    }

    const QJSValue overrides = settings.isEmpty() ? QJSValue{QJSValue::UndefinedValue} : m_engine->toScriptValue(settings);
    const QJSValue result    = m_compute.call({arr, overrides, QJSValue{playing}});
    if(result.isError()) {
        qCWarning(GEORGIA_COLORS) << "Colour computation failed:" << result.property(u"lineNumber"_s).toInt()
                                  << result.toString();
        return palette;
    }

    copyColours(result.property(u"gr"_s), palette.gr);
    copyColours(result.property(u"pl"_s), palette.pl);
    copyColours(result.property(u"lib"_s), palette.lib);
    return palette;
}
} // namespace Fooyin::Georgia
