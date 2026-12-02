#include "instance.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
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

bool validShow(const QString &what)
{
    static const QRegularExpression re(QStringLiteral("^([1-9][0-9]{0,8}|scheduler)$"));
    return re.match(what).hasMatch();
}

static QString showFile()
{
    return socketPath().section(u'/', 0, -2) + QStringLiteral("/uqtasks-show");
}

void leaveShow(const QString &what)
{
    QFile f(showFile());
    if (validShow(what) && f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(what.toUtf8());
}

QString takeShow()
{
    const QString path = showFile();
    const QFileInfo info(path);
    if (!info.exists())
        return {};
    QFile f(path);
    const QString what = f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.read(16)).trimmed() : QString();
    QFile::remove(path);
    // Only a fresh one: a window that never started mustn't leave a later start somewhere odd.
    const bool fresh = info.lastModified().secsTo(QDateTime::currentDateTime()) < 30;
    return fresh && validShow(what) ? what : QString();
}

bool raiseRunning(const QString &what)
{
    QLocalSocket s;
    s.connectToServer(socketPath());
    if (!s.waitForConnected(500))
        return false;
    s.write(validShow(what) ? "s" + what.toUtf8() + "\n" : QByteArray("r"));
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
                const QByteArray head = c->peek(1);
                QString what;
                if (head == "s") {
                    if (!c->canReadLine())
                        return;   // the rest is on its way
                    what = QString::fromUtf8(c->readLine(32).mid(1)).trimmed();
                } else if (c->read(1) != "r") {
                    return;
                }
                c->write("k");
                c->flush();
                emit raiseRequested();
                if (validShow(what))
                    emit showRequested(what);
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
