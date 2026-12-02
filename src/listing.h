// The window's list as rows, from one Snapshot: in Apps view a section per kind (Apps,
// Background processes, Other users and system), each app with its processes under it when
// expanded; in Processes view every process in one list. Sorted and searched here, so the QML
// only draws rows.
#pragma once

#include "sampler.h"

#include <QSet>

namespace uqtasks {

struct Item {
    enum Type { Section, Group, Proc };
    Type type = Proc;
    QString key;       // "section:apps", a Group key, or "pid:<pid>:<start>"
    QString name;
    QString detail;    // window title, or the command line
    QString icon;
    QString user;
    QString program;   // the name scdr's rules match (the main process's program)
    double cpu = 0;
    double gpu = 0;
    quint64 mem = 0;
    quint64 vram = 0;
    int pid = 0;       // the main process
    int count = 0;     // processes in it (a section: rows in it)
    int depth = 0;
    int threads = 0;
    bool expanded = false;
    bool expandable = false;
    bool mine = false; // every process in it is the person's own
    char state = '?';
    QList<int> pids;
};

struct ListOptions {
    bool apps = true;          // Apps view, else Processes
    bool showSystem = false;   // other users' and the system's processes too
    QString sort = QStringLiteral("cpu"); // name, cpu, memory, gpu
    QString search;
    QSet<QString> expanded;    // group keys shown open
};

/// The rows for `snap` under `opt`.
QList<Item> buildList(const Snapshot &snap, const ListOptions &opt);

/// Whether a process or group matches the search words (all of them, any case).
bool matches(const QStringList &words, const QStringList &fields);

} // namespace uqtasks
