#include "uqwheel.h"
#include "app.h"
#include "cli.h"
#include "iconprovider.h"
#include "instance.h"
#include "uqdiag.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QProcess>
#include <QStandardPaths>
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
    // `show PID|scheduler`: hand it to the open window, else start one that picks it up. It
    // returns at once, so scdr's page and widget can run it as a command.
    if (args.value(0) == QLatin1String("show")) {
        QCoreApplication core(argc, argv);
        const QString what = args.value(1);
        if (!uqtasks::validShow(what) || args.size() != 2) {
            QTextStream(stderr) << "usage: uqtasks show PID|scheduler\n";
            return 2;
        }
        if (uqtasks::raiseRunning(what))
            return 0;
        uqtasks::leaveShow(what);
        // Through uQ's launcher where there is one, so the window gets its own app scope.
        const QString uqctl = QStandardPaths::findExecutable(QStringLiteral("uqctl"));
        if (!uqctl.isEmpty()
            && QProcess::execute(uqctl, {QStringLiteral("launch"), QStringLiteral("io.github.asafelobotomy.uqtasks")}) == 0)
            return 0;
        return QProcess::startDetached(QCoreApplication::applicationFilePath(), {}) ? 0 : 1;
    }
    const bool newWindow = args.contains(QStringLiteral("--new-window"));
    QString show = args.indexOf(QStringLiteral("--show")) >= 0
        ? args.value(args.indexOf(QStringLiteral("--show")) + 1) : QString();

    QGuiApplication gui(argc, argv);
    // The mouse wheel only scrolls: it never changes a drop-down box, slider or number box the
    // pointer is over (uQ's uq-wheel kit).
    uqwheel::guardQuick();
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
        if (uqtasks::raiseRunning(show))
            return 0;
        server.listen();
    }
    if (!uqtasks::validShow(show))
        show = uqtasks::takeShow();

    uqtasks::App app(nullptr);
    QObject::connect(&server, &uqtasks::InstanceServer::raiseRequested, &app, &uqtasks::App::raiseRequested);
    QObject::connect(&server, &uqtasks::InstanceServer::showRequested, &app, &uqtasks::App::showRequested);
    app.setStartShow(show);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("appicon"), new uqtasks::IconProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &gui,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Uqtasks", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    return QGuiApplication::exec();
}
