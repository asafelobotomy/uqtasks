#include "windows.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QLocalSocket>

namespace uqtasks {

QString hyprSocket()
{
    const QString sig = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    const QString run = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (sig.isEmpty() || sig.contains(u'/') || !QDir::isAbsolutePath(run))
        return {};
    const QString path = run + QLatin1String("/hypr/") + sig + QLatin1String("/.socket.sock");
    return QFileInfo::exists(path) ? path : QString();
}

QList<Window> readWindows(int timeoutMs)
{
    const QString path = hyprSocket();
    if (path.isEmpty())
        return {};
    QLocalSocket sock;
    sock.connectToServer(path);
    if (!sock.waitForConnected(timeoutMs))
        return {};
    sock.write("j/clients");
    sock.flush();
    QByteArray reply;
    QElapsedTimer clock;
    clock.start();
    while (sock.state() == QLocalSocket::ConnectedState && clock.elapsed() < timeoutMs
           && reply.size() < (8 << 20)) {
        if (sock.waitForReadyRead(int(timeoutMs - clock.elapsed())))
            reply += sock.readAll();
        else
            break;
    }
    reply += sock.readAll();
    return parseClients(reply);
}

} // namespace uqtasks
