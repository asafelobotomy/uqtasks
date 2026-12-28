// One look at the machine: every process with its processor, memory and graphics use since the
// previous look, grouped into apps, and the machine's totals. Runs off the window's thread
// (the app's Worker); everything here is plain data.
#pragma once

#include "apps.h"
#include "cards.h"
#include "gpuuse.h"
#include "perf.h"
#include "procfs.h"
#include "system.h"

#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <optional>

namespace uqtasks {

struct Row {
    Process proc;
    QString user;
    double cpu = 0;    // percent of the whole machine, or of one core (Sampler::perCore)
    double gpu = 0;    // percent of the busiest engine
    quint64 vram = 0;
};

struct Snapshot {
    double cpu = 0;
    QList<double> cores;
    std::optional<Memory> memory;
    std::optional<double> tempC;
    QList<Gpu> gpus;       // the built-in card first
    QList<Row> rows;       // by pid
    QList<Group> groups;
    Machine machine;       // disks, network, clock, pressure
    qint64 me = -1;
    bool first = true;     // no earlier look: every rate is 0
};

class Sampler {
public:
    explicit Sampler(QString procRoot = QStringLiteral("/proc"), QString sysRoot = QStringLiteral("/sys"));

    /// Looks again. `windows` are the open windows (Hyprland's clients), for grouping.
    Snapshot sample(const QList<Window> &windows);

    /// Processor use as a share of one core (top's way) instead of the whole machine.
    bool perCore = false;
    /// Read graphics use per process (costs a look at every open file of your processes).
    bool readGpu = true;
    /// Re-read the desktop entries on the next look (new apps installed).
    void reloadApps() { m_appsLoaded = false; }
    /// The person's uid (getuid(); tests set another).
    qint64 me;

private:
    QString m_proc;
    System m_system;
    Cards m_cards;
    PerfReader m_perf;
    DesktopIndex m_index;
    bool m_appsLoaded = false;
    QStringList m_appDirs;
    std::optional<CpuStat> m_lastCpu;
    QHash<int, quint64> m_lastTicks;   // by pid, with the start time to catch reused pids
    QHash<int, quint64> m_lastStart;
    QHash<int, GpuUse> m_lastGpu;
    QHash<quint64, DrmClient> m_lastClients;   // every card client seen, once each
    QElapsedTimer m_clock;
    QHash<qint64, QString> m_users;

public:
    /// Where desktop entries are read from (DesktopIndex::defaultDirs() unless set).
    void setAppDirs(const QStringList &dirs) { m_appDirs = dirs; m_appsLoaded = false; }
    QString userName(qint64 uid);
};

} // namespace uqtasks
