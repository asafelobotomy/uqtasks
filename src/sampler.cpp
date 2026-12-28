#include "sampler.h"

#include <pwd.h>
#include <unistd.h>

namespace uqtasks {

Sampler::Sampler(QString procRoot, QString sysRoot)
    : me(qint64(getuid())), m_proc(procRoot), m_system(procRoot, sysRoot), m_cards(procRoot, sysRoot), m_perf(procRoot, sysRoot)
{
}

QString Sampler::userName(qint64 uid)
{
    if (uid < 0)
        return {};
    const auto it = m_users.constFind(uid);
    if (it != m_users.constEnd())
        return *it;
    QString name = QString::number(uid);
    struct passwd pw;
    struct passwd *found = nullptr;
    char buf[4096];
    if (getpwuid_r(uid_t(uid), &pw, buf, sizeof buf, &found) == 0 && found)
        name = QString::fromLocal8Bit(found->pw_name);
    m_users.insert(uid, name);
    return name;
}

Snapshot Sampler::sample(const QList<Window> &windows)
{
    Snapshot snap;
    snap.me = me;
    if (!m_appsLoaded) {
        m_index = DesktopIndex();
        m_index.load(m_appDirs.isEmpty() ? DesktopIndex::defaultDirs() : m_appDirs);
        m_appsLoaded = true;
    }
    const bool first = !m_clock.isValid();
    const double seconds = first ? 0 : double(m_clock.nsecsElapsed()) / 1e9;
    const quint64 elapsedNs = first ? 0 : quint64(m_clock.nsecsElapsed());
    m_clock.restart();
    snap.first = first;

    const auto cpu = m_system.cpu();
    const int cores = cpu && !cpu->cores.isEmpty() ? int(cpu->cores.size()) : 1;
    if (cpu && m_lastCpu) {
        snap.cpu = busyPercent(m_lastCpu->all, cpu->all);
        for (int i = 0; i < cpu->cores.size(); ++i)
            snap.cores.append(i < m_lastCpu->cores.size() ? busyPercent(m_lastCpu->cores.at(i), cpu->cores.at(i)) : 0);
    }
    if (cpu)
        m_lastCpu = cpu;
    snap.memory = m_system.memory();
    snap.tempC = m_system.temperature();
    snap.gpus = m_cards.read();
    const QHash<int, NvidiaUse> nvidia = readGpu ? m_cards.nvidiaApps() : QHash<int, NvidiaUse>();
    snap.machine = m_perf.read(seconds);

    QHash<int, quint64> ticks, starts;
    QHash<int, GpuUse> gpus;
    QHash<quint64, DrmClient> clients;
    QList<Process> procs;
    const quint64 page = System::pageSize();
    const double scale = 100.0 / System::hz() / (perCore ? 1 : cores);
    for (int pid : listPids(m_proc)) {
        auto p = readProcess(m_proc, pid, page);
        if (!p)
            continue;
        Row row;
        row.proc = *p;
        row.user = userName(p->uid);
        const bool same = m_lastStart.value(pid, ~quint64(0)) == p->start;
        if (same && seconds > 0 && p->ticks >= m_lastTicks.value(pid))
            row.cpu = round1(double(p->ticks - m_lastTicks.value(pid)) / seconds * scale);
        ticks.insert(pid, p->ticks);
        starts.insert(pid, p->start);
        if (readGpu && p->uid == me) {
            const GpuUse use = readGpuUse(m_proc, pid);
            if (use.any) {
                if (same)
                    row.gpu = round1(gpuPercent(m_lastGpu.value(pid), use, elapsedNs));
                row.vram = use.vram;
                for (auto it = use.clients.cbegin(); it != use.clients.cend(); ++it)
                    clients.insert(it.key(), it.value());
                gpus.insert(pid, use);
            }
        }
        // NVIDIA's own driver tells through nvidia-smi instead, a card of its own beside the rest.
        if (const auto nv = nvidia.constFind(pid); nv != nvidia.cend()) {
            row.gpu = qMax(row.gpu, round1(nv->busy));
            row.vram += nv->vram;
        }
        snap.rows.append(row);
        procs.append(*p);
    }
    m_lastTicks = ticks;
    m_lastStart = starts;
    m_lastGpu = gpus;
    // No number from the card itself: add up the programs using it. Without their readings (the
    // setting is off) there is nothing true to show.
    if (!readGpu)
        snap.gpus.removeIf([](const Gpu &g) { return g.fromClients; });
    for (Gpu &g : snap.gpus) {
        if (!g.fromClients)
            continue;
        const CardUse use = cardBusy(m_lastClients, clients, elapsedNs, g.pdev);
        g.busy = round1(use.busy);
        g.vramUsed = use.vram;
    }
    m_lastClients = clients;
    snap.groups = groupProcesses(procs, windows, me, m_index);
    return snap;
}

} // namespace uqtasks
