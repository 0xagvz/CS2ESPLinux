#include "esp.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QString>
#include <QUrl>

namespace cheatcs::esp
{

int runESP(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QString qmlPath = QCoreApplication::applicationDirPath() + QStringLiteral("/esp/esp.qml");
    if (!QFile::exists(qmlPath))
        qmlPath = QStringLiteral("esp/esp.qml");

    QQmlApplicationEngine engine;

    const QString localQmlPath =
        QDir::homePath() + QStringLiteral("/.local/qt6-devel/usr/lib64/qt6/qml");
    if (QDir(localQmlPath).exists())
        engine.addImportPath(localQmlPath);

    engine.load(QUrl::fromLocalFile(qmlPath));

    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}

} // namespace cheatcs::esp
