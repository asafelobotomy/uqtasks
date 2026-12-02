#include "app.h"
#include "cli.h"
#include "iconprovider.h"
#include "instance.h"
#include "uqdiag.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>

int main(int argc, char **argv)
{
    // uQ's log format and crash records (uQ's native/uq-diag).
    uqdiag::init("uqtasks", UQTASKS_VERSION);
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args.append(QString::fromLocal8Bit(argv[i]));

    if (uqtasks::isCliCommand(args)) {
        QCoreApplication core(argc, argv);
        QTextStream out(stdout), err(stderr);
        return uqtasks::runCli(args, out, err);
    }
    const bool newWindow = args.contains(QStringLiteral("--new-window"));

    QGuiApplication gui(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("uqtasks"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("uQ Tasks"));
    QGuiApplication::setApplicationVersion(QStringLiteral(UQTASKS_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("io.github.asafelobotomy.uqtasks"));
    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("io.github.asafelobotomy.uqtasks"),
                                                    QIcon(QStringLiteral(":/qt/qml/Uqtasks/icons/uqtasks.svg"))));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        QQuickStyle::setStyle(QStringLiteral("Basic"));

    uqtasks::InstanceServer server;
    if (!newWindow) {
        if (uqtasks::raiseRunning())
            return 0;
        server.listen();
    }

    uqtasks::App app;
    QObject::connect(&server, &uqtasks::InstanceServer::raiseRequested, &app, &uqtasks::App::raiseRequested);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("appicon"), new uqtasks::IconProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &gui,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Uqtasks", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    return QGuiApplication::exec();
}
