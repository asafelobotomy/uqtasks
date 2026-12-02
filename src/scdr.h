// scdr, uQ's priority daemon, on the system bus (org.scdr.Daemon1): which profile each process
// gets and why (read every few seconds while the window shows), the profiles there are, its
// State (scheduler, power profile, roles, what is boosted; followed through PropertiesChanged),
// Explain for one process, Pause and Resume, and giving a program a profile through
// SetAppProfile (SetSettings on scdr before 0.6). polkit asks for the password for writes.
// Without scdr, `available` is false and the Priority column stays empty.
#pragma once

#include "scdrrules.h"

#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace uqtasks {

class Scdr : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("App.scdr")
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged)

public:
    explicit Scdr(QObject *parent = nullptr);
    bool available() const { return m_available; }
    QStringList profiles() const { return m_profiles; }
    bool busy() const { return m_busy; }
    QVariantMap state() const { return m_state; }
    const QHash<int, Priority> &priorities() const { return m_priorities; }
    void setRunning(bool on);

    /// {profile, why, rule} for a process: what scdr applies now, and the profile this
    /// program's own rule gives ("" when it has none).
    Q_INVOKABLE QVariantMap priorityOf(int pid, const QString &program) const;
    /// Gives `program` the profile (a rule in scdr's settings); "" removes its rule so scdr
    /// decides again. The answer comes as `priorityDone`.
    Q_INVOKABLE void setPriority(const QString &program, const QString &profile);
    /// Why `pid` has its priorities (scdr's Explain); the answer comes as `explained`.
    Q_INVOKABLE void explain(int pid);
    /// Pause (scdr puts back everything it changed) or resume; the result shows in `state`.
    Q_INVOKABLE void setPaused(bool paused);

signals:
    void changed();
    void busyChanged();
    void prioritiesChanged();
    /// `error` is "" when it was saved, "cancelled" when the password prompt was closed.
    void priorityDone(const QString &program, const QString &error);
    void stateChanged();
    /// scdr's Explain report as a map, or {error}.
    void explained(int pid, const QVariantMap &report);
    /// A pause or resume that failed ("cancelled" for a closed password prompt).
    void pauseFailed(const QString &error);

private:
    void poll();
    void readSettings();
    void finish(const QString &program, const QString &error);
    void setPriorityOld(const QString &program, const QString &profile);
    void readState();
    Q_SLOT void propertiesChanged(const QString &iface, const QVariantMap &changed, const QStringList &invalid);
    QVariantMap m_state;
    bool m_watching = false;
    bool m_available = false;
    bool m_busy = false;
    QStringList m_profiles;
    QJsonObject m_layer;
    QHash<int, Priority> m_priorities;
    QTimer m_timer;
    int m_settingsAge = 0;
};

} // namespace uqtasks
