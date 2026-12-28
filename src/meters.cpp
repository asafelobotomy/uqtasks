#include "meters.h"

namespace uqtasks {

void Meters::push(QVariantList &list, double v)
{
    list.append(v);
    while (list.size() > kHistory)
        list.removeFirst();
}

void Meters::update(const Snapshot &snap)
{
    m_cpu = snap.cpu;
    m_cores.clear();
    for (double c : snap.cores)
        m_cores.append(c);
    if (snap.memory) {
        m_memTotal = double(snap.memory->total);
        m_memUsed = double(snap.memory->total - qMin(snap.memory->available, snap.memory->total));
        m_swapTotal = double(snap.memory->swapTotal);
        m_swapUsed = double(snap.memory->swapTotal - qMin(snap.memory->swapFree, snap.memory->swapTotal));
    }
    m_gpus.clear();
    QHash<QString, QVariantList> hist;   // a card that went away takes its history with it
    for (const Gpu &g : snap.gpus) {
        QVariantList h = m_gpuHist.value(g.id);
        if (!snap.first)
            push(h, g.busy);
        hist.insert(g.id, h);
        m_gpus.append(QVariantMap{{"name", g.name},
                                  {"busy", g.busy},
                                  {"asleep", g.asleep},
                                  {"vramUsed", double(g.vramUsed)},
                                  {"vramTotal", double(g.vramTotal)},
                                  {"tempC", g.tempC ? QVariant(*g.tempC) : QVariant()},
                                  {"history", h}});
    }
    m_gpuHist = hist;
    m_temp = snap.tempC ? QVariant(*snap.tempC) : QVariant();
    m_processes = int(snap.rows.size());
    m_threads = 0;
    for (const Row &r : snap.rows)
        m_threads += r.proc.threads;
    if (!snap.first) {
        push(m_cpuHist, m_cpu);
        push(m_memHist, m_memTotal > 0 ? m_memUsed / m_memTotal * 100.0 : 0);
        m_ready = true;
    }
    emit changed();
}

} // namespace uqtasks
