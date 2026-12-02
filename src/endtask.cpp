#include "endtask.h"

#include <cerrno>
#include <csignal>
#include <unistd.h>

namespace uqtasks {

Sent signalProcess(int pid, bool force)
{
    if (pid <= 1 || pid == getpid())
        return Sent::Refused;
    if (::kill(pid, force ? SIGKILL : SIGTERM) == 0)
        return Sent::Ok;
    return errno == ESRCH ? Sent::Gone : Sent::NotAllowed;
}

QStringList pkexecArgs(const QList<int> &pids, bool force)
{
    QStringList args{QStringLiteral("/usr/bin/kill"), QStringLiteral("-s"),
                     force ? QStringLiteral("KILL") : QStringLiteral("TERM"), QStringLiteral("--")};
    for (int pid : pids)
        if (pid > 1)
            args.append(QString::number(pid));
    return args;
}

QString riskOf(const QString &program)
{
    static const QStringList session = {"Hyprland", "hyprland", "Xwayland", "systemd", "uqd",
                                        "quickshell", "qs", "greetd", "dbus-daemon", "dbus-broker",
                                        "dbus-broker-launch", "uwsm"};
    static const QStringList sound = {"pipewire", "pipewire-pulse", "wireplumber"};
    static const QStringList net = {"NetworkManager", "iwd", "wpa_supplicant"};
    if (session.contains(program))
        return QStringLiteral("This is part of your desktop session: ending it can close the session and "
                              "everything open in it.");
    if (sound.contains(program))
        return QStringLiteral("Sound stops until it starts again.");
    if (net.contains(program))
        return QStringLiteral("The network disconnects until it starts again.");
    return {};
}

} // namespace uqtasks
