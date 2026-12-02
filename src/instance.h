// One uQ Tasks window per session: starting it again (the sysmon island, the launcher, the
// keyboard shortcut) brings the open window forward. The window listens on a local socket in
// $XDG_RUNTIME_DIR.
#pragma once

#include <QLocalServer>
#include <QObject>

namespace uqtasks {

/// $UQTASKS_SOCKET, else $XDG_RUNTIME_DIR/uqtasks.sock (or a per-user name in /tmp).
QString socketPath();

/// Asks the running window to come forward; false when none answers.
bool raiseRunning();

class InstanceServer : public QObject {
    Q_OBJECT
public:
    explicit InstanceServer(QObject *parent = nullptr);
    /// Starts listening; false when another window already does.
    bool listen();

signals:
    void raiseRequested();

private:
    QLocalServer m_server;
};

} // namespace uqtasks
