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
    m_gpu.clear();
    if (snap.gpu)
        m_gpu = {{"name", snap.gpu->name},
                 {"busy", snap.gpu->busy},
                 {"vramUsed", double(snap.gpu->vramUsed)},
                 {"vramTotal", double(snap.gpu->vramTotal)},
                 {"tempC", snap.gpu->tempC ? QVariant(*snap.gpu->tempC) : QVariant()}};
    m_temp = snap.tempC ? QVariant(*snap.tempC) : QVariant();
    m_processes = int(snap.rows.size());
    m_threads = 0;
    for (const Row &r : snap.rows)
        m_threads += r.proc.threads;
    if (!snap.first) {
        push(m_cpuHist, m_cpu);
        push(m_memHist, m_memTotal > 0 ? m_memUsed / m_memTotal * 100.0 : 0);
        push(m_gpuHist, snap.gpu ? snap.gpu->busy : 0);
        m_ready = true;
    }
    emit changed();
}

} // namespace uqtasks
