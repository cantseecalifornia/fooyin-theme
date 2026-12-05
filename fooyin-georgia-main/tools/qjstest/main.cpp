#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJSEngine>
#include <cstdio>
static void out(const QString& s) { fprintf(stderr, "%s\n", qPrintable(s)); }
int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QFile f(QString::fromLocal8Bit(argv[1])); if(!f.open(QIODevice::ReadOnly)) { out("cannot open"); return 2; }
    const QString src = QString::fromUtf8(f.readAll());
    QJSEngine e;
    QElapsedTimer t; t.start();
    QJSValue r = e.evaluate(src, QStringLiteral("bundle.js"));
    if (r.isError()) { out(QStringLiteral("ERR line %1: %2").arg(r.property("lineNumber").toInt()).arg(r.toString())); return 1; }
    out(QStringLiteral("load ms %1").arg(t.elapsed()));
    t.restart();
    QFile sf(QString::fromLocal8Bit(argv[2])); sf.open(QIODevice::ReadOnly); e.globalObject().setProperty("__s", e.evaluate("(" + QString::fromUtf8(sf.readAll()) + ")"));
    QJSValue res = e.evaluate(QStringLiteral("JSON.stringify(__s.map(function(s){return georgiaComputeColors(s)}))"));
    if (res.isError()) { out(QStringLiteral("ERR2 line %1: %2").arg(res.property("lineNumber").toInt()).arg(res.toString())); return 1; }
    out(QStringLiteral("compute ms %1").arg(t.elapsed()));
    QFile of(QString::fromLocal8Bit(argv[3])); of.open(QIODevice::WriteOnly); of.write(res.toString().toUtf8());
}
