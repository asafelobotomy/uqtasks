// One uQ Tasks window per session: starting it again (the sysmon island, the launcher, the
// keyboard shortcut) brings the open window forward. The window listens on a local socket in
// $XDG_RUNTIME_DIR. `uqtasks show PID` (scdr's page and widget) brings it forward at a process.
#pragma once

#include <QLocalServer>
#include <QObject>

namespace uqtasks {

/// $UQTASKS_SOCKET, else $XDG_RUNTIME_DIR/uqtasks.sock (or a per-user name in /tmp).
QString socketPath();

/// Asks the running window to come forward, showing `what` (a PID, or "scheduler") when given;
/// false when none answers.
bool raiseRunning(const QString &what = {});
/// Whether `what` is something `show` can show: a PID or "scheduler".
bool validShow(const QString &what);
/// A `show` left for a window that is starting ($XDG_RUNTIME_DIR/uqtasks-show), and taking it.
void leaveShow(const QString &what);
QString takeShow();

class InstanceServer : public QObject {
    Q_OBJECT
public:
    explicit InstanceServer(QObject *parent = nullptr);
    /// Starts listening; false when another window already does.
    bool listen();

signals:
    void raiseRequested();
    void showRequested(const QString &what);

private:
    QLocalServer m_server;
};

} // namespace uqtasks
