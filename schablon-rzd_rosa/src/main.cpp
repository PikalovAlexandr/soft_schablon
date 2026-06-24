#include "core/RzdAppController.h"
#include "core/RzdBuild.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFont>
#include <QGuiApplication>
#include <QMessageBox>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QtQml>

#include <cstring>
#include <unistd.h>

namespace {

QString formatQmlErrors(QQmlApplicationEngine *engine, const QUrl &url)
{
    QString text = QStringLiteral("Не удалось загрузить интерфейс:\n") + url.toString();
    QQmlComponent probe(engine, url);
    while (probe.isLoading())
        QCoreApplication::processEvents();
    const QList<QQmlError> errors = probe.errors();
    for (const QQmlError &error : errors)
        text += QStringLiteral("\n\n") + error.toString();
    return text;
}

bool argvHasFlag(int argc, char *argv[], const char *name, const char *shortName)
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], name) == 0)
            return true;
        if (shortName && std::strcmp(argv[i], shortName) == 0)
            return true;
    }
    return false;
}

void applyKioskPlatformEnv(int argc, char *argv[])
{
    if (argvHasFlag(argc, argv, "--windowed", "-w"))
        return;

    const bool kiosk = argvHasFlag(argc, argv, "--kiosk", "-k")
                       || qEnvironmentVariableIntValue("RZD_KIOSK") != 0;
    if (!kiosk)
        return;

    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "wayland");
    if (!qEnvironmentVariableIsSet("QT_WAYLAND_DISABLE_WINDOWDECORATION"))
        qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    if (!qEnvironmentVariableIsSet("QT_QUICK_CONTROLS_MOBILE"))
        qputenv("QT_QUICK_CONTROLS_MOBILE", "1");
    if (!qEnvironmentVariableIsSet("XDG_RUNTIME_DIR")) {
        const QByteArray runtimeDir = "/run/user/" + QByteArray::number(getuid());
        qputenv("XDG_RUNTIME_DIR", runtimeDir.constData());
    }
    if (!qEnvironmentVariableIsSet("WAYLAND_DISPLAY"))
        qputenv("WAYLAND_DISPLAY", "wayland-0");
}

} // namespace

int main(int argc, char *argv[])
{
    applyKioskPlatformEnv(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("Infosignal"));
    QCoreApplication::setApplicationName(QStringLiteral("schablon-rzd_rosa"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QGuiApplication::setDesktopFileName(QStringLiteral("rosa.schablon-rzd"));

    QApplication app(argc, argv);

    QFont uiFont(QStringLiteral("DejaVu Sans"));
    uiFont.setStyleHint(QFont::SansSerif);
    QApplication::setFont(uiFont);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("RZD PTA instrument template client"));
    parser.addHelpOption();
    QCommandLineOption emulatorOpt(
        {QStringLiteral("e"), QStringLiteral("emulator")},
        QStringLiteral("Connect to protocol emulator"));
    QCommandLineOption kioskOpt(
        {QStringLiteral("k"), QStringLiteral("kiosk")},
        QStringLiteral("Fullscreen frameless window"));
    QCommandLineOption windowedOpt(
        {QStringLiteral("w"), QStringLiteral("windowed")},
        QStringLiteral("Resizable window with title bar"));
    parser.addOption(emulatorOpt);
    parser.addOption(kioskOpt);
    parser.addOption(windowedOpt);
    parser.process(app);

    RzdAppController controller;
    const bool kioskMode = !parser.isSet(windowedOpt)
                           && (parser.isSet(kioskOpt)
                               || qEnvironmentVariableIntValue("RZD_KIOSK") != 0);
    controller.setKioskMode(kioskMode);

    if (parser.isSet(emulatorOpt)) {
        controller.connection()->setTransportKindString(QStringLiteral("emulator"));
        controller.connection()->saveSettings();
        controller.setAutoConnectEmulator(true);
    }

    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/theme/Theme.qml")),
                             "RzdTheme", 1, 0, "Theme");
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/theme/ColorConstants.qml")),
                             "RzdTheme", 1, 0, "Colors");
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/i18n/Strings.qml")),
                             "RzdI18n", 1, 0, "Strings");

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/qml"));
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    const QUrl url(QStringLiteral("qrc:/qml/Root.qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &app,
        [url, &engine](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) {
                const QString text = formatQmlErrors(&engine, url);
                qCritical("%s", qPrintable(text));
                QMessageBox::critical(nullptr, QStringLiteral("schablon-rzd_rosa"), text);
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        const QString text = formatQmlErrors(&engine, url);
        qCritical("%s", qPrintable(text));
        QMessageBox::critical(nullptr, QStringLiteral("schablon-rzd_rosa"), text);
        return -1;
    }

    if (parser.isSet(emulatorOpt)) {
        QMetaObject::invokeMethod(&controller, "connectTransport", Qt::QueuedConnection);
    }

    return app.exec();
}
