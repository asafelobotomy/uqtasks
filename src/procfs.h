// Reading one process from /proc: the parsers are pure (tests feed them text), `readProcess`
// reads the files under a /proc root (a fixture folder in tests). Only what the window shows is
// read: stat, statm, status (owner), cmdline, cgroup (the app's systemd unit) and the exe link.
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <optional>

namespace uqtasks {

struct Stat {
    QString comm;       // the kernel's name (15 characters at most)
    char state = '?';   // R, S, D, Z, T, I …
    int ppid = 0;
    quint64 ticks = 0;  // utime + stime, in clock ticks
    int nice = 0;
    int threads = 1;
    quint64 start = 0;  // start time, ticks after boot
};

/// /proc/<pid>/stat. The name may hold spaces and ")": everything after the last ")" is fields.
std::optional<Stat> parseStat(const QByteArray &text);
/// The resident set in bytes from /proc/<pid>/statm (`size resident shared …`, in pages).
quint64 parseRss(const QByteArray &statm, quint64 pageSize);
/// The real uid from /proc/<pid>/status (`Uid:\treal\teffective…`), or -1.
qint64 parseUid(const QByteArray &status);
/// /proc/<pid>/cmdline: NUL-separated arguments.
QStringList parseCmdline(const QByteArray &text);
/// The systemd unit the process runs in, from /proc/<pid>/cgroup (cgroup v2: `0::/user.slice/…`):
/// the last `.scope` or `.service` in the path, "" when none.
QString parseUnit(const QByteArray &cgroup);
/// The desktop app a unit was started for, as a key (see `appKey`), from systemd's naming:
/// `app-[<launcher>-]<id>-<random>.scope` or `app-[<launcher>-]<id>@<random>.service`
/// (uQ's own: `app-uq-org_mozilla_firefox-1a2b3c4d.scope`). "" for any other unit.
QString appFromUnit(const QString &unit);
/// A desktop id made comparable however it was escaped: `\x2d` back to "-", ".desktop" dropped,
/// every character but letters, digits, "-" and "_" made "_", lower case.
QString appKey(const QString &id);
/// The same for an id known to be without its ".desktop" (a unit's, or a desktop file's name with
/// it cut off once): nothing is dropped, so Telegram's `org.telegram.desktop` stays itself.
QString stemKey(const QString &stem);

struct Process {
    int pid = 0;
    int ppid = 0;
    qint64 uid = -1;
    QString name;      // the program: exe's file name, else argv[0]'s, else comm
    QString comm;
    QStringList cmdline;
    char state = '?';
    int nice = 0;
    int threads = 1;
    quint64 ticks = 0;
    quint64 rss = 0;
    quint64 start = 0;
    QString unit;
    QString app;       // appFromUnit(unit)
};

/// One process from `<procRoot>/<pid>`, or nothing when it is gone (or a kernel thread, which
/// has no cmdline and no memory, when `kernelThreads` is false).
std::optional<Process> readProcess(const QString &procRoot, int pid, quint64 pageSize,
                                   bool kernelThreads = false);
/// Every numeric entry of `procRoot`.
QList<int> listPids(const QString &procRoot);
/// The program name for a process: the exe link's file name (without " (deleted)"), else
/// argv[0]'s, else comm. Interpreters keep their own name (python, not the script).
QString programName(const QString &exeTarget, const QStringList &cmdline, const QString &comm);

} // namespace uqtasks
