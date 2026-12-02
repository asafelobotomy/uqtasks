#include "instance.h"

#include <QDir>
#include <QLocalSocket>
#include <unistd.h>

namespace uqtasks {

QString socketPath()
{
    const QString env = qEnvironmentVariable("UQTASKS_SOCKET");
    if (!env.isEmpty())
        return env;
    const QString run = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (QDir::isAbsolutePath(run))
        return run + QStringLiteral("/uqtasks.sock");
    return QStringLiteral("/tmp/uqtasks-%1.sock").arg(getuid());
}

bool raiseRunning()
{
    QLocalSocket s;
    s.connectToServer(socketPath());
    if (!s.waitForConnected(500))
        return false;
    s.write("r");
    // The window answers one byte once it is coming forward.
    return s.waitForBytesWritten(1000) && s.waitForReadyRead(3000) && s.read(1) == "k";
}

InstanceServer::InstanceServer(QObject *parent) : QObject(parent)
{
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *c = m_server.nextPendingConnection()) {
            connect(c, &QLocalSocket::disconnected, c, &QObject::deleteLater);
            connect(c, &QLocalSocket::readyRead, c, [this, c] {
                if (c->read(1) != "r")
                    return;
                c->write("k");
                c->flush();
                emit raiseRequested();
            });
        }
    });
}

bool InstanceServer::listen()
{
    const QString path = socketPath();
    if (m_server.listen(path))
        return true;
    // A socket left behind by a window that crashed: nobody answers on it.
    QLocalSocket probe;
    probe.connectToServer(path);
    if (probe.waitForConnected(300))
        return false;
    QLocalServer::removeServer(path);
    return m_server.listen(path);
}

} // namespace uqtasks
