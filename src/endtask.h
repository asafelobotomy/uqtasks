// Ending processes: a polite stop (SIGTERM, the app may save and close) or a forced one
// (SIGKILL). The person's own processes are signalled directly; other users' and the system's
// go through `pkexec kill`, so polkit asks for an administrator's password once for all of them.
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace uqtasks {

enum class Sent { Ok, Gone, NotAllowed, Refused };

/// Signals one process (never pid 1 or this program: Refused).
Sent signalProcess(int pid, bool force);

/// The `pkexec` command line for other users' processes.
QStringList pkexecArgs(const QList<int> &pids, bool force);

/// What ending a program with this name does beyond closing it, for the confirm dialog
/// ("Your desktop session ends."), or "" when nothing more.
QString riskOf(const QString &program);

} // namespace uqtasks
