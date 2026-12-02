// Which app each process belongs to, the way uQ's window list sees apps: the desktop app its
// systemd unit was started for (uQ starts every app in `app-uq-<id>-<n>.scope`), else the window
// it or a parent shows, else its service. Names and icons come from the desktop entries.
#pragma once

#include "procfs.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace uqtasks {

struct DesktopApp {
    QString id;     // file name without .desktop
    QString name;
    QString icon;
};

/// The desktop entries, found by id, StartupWMClass, the program Exec runs, or the id's last
/// dotted part ("firefox" for org.mozilla.firefox), in that order.
class DesktopIndex {
public:
    /// Reads every `applications/*.desktop` under `dataDirs` (earlier dirs win).
    void load(const QStringList &dataDirs);
    /// Adds one entry from its text (tests use this directly).
    void add(const QString &id, const QByteArray &text);
    /// The entry for an app key, window class or program name, or nullptr.
    const DesktopApp *find(const QString &key) const;
    int size() const { return int(m_apps.size()); }
    /// $XDG_DATA_HOME, $XDG_DATA_DIRS (or /usr/local/share:/usr/share) and Flatpak's exports.
    static QStringList defaultDirs();

private:
    QList<DesktopApp> m_apps;
    QHash<QString, int> m_byId, m_byClass, m_byExec, m_byTail;
};

struct Window {
    int pid = 0;
    QString cls;
    QString title;
};

/// Hyprland's `j/clients` answer: every window's pid, class and title.
QList<Window> parseClients(const QByteArray &json);

enum class Kind { App, Background, System };

struct Group {
    QString key;        // stable between samples: "app:<key>", "unit:<unit>" or "pid:<pid>"
    Kind kind = Kind::Background;
    QString name;
    QString icon;
    QList<int> pids;    // the first is the group's main process
    QStringList titles; // its windows' titles
};

/// Groups `procs` (sorted by pid) into apps, background services and other users' processes.
/// `me` is the person's uid.
QList<Group> groupProcesses(const QList<Process> &procs, const QList<Window> &windows, qint64 me,
                            const DesktopIndex &index);

} // namespace uqtasks
