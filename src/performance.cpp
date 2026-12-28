#include "performance.h"

namespace uqtasks {

static QVariantList toList(const QList<double> &values)
{
    QVariantList out;
    out.reserve(values.size());
    for (double v : values)
        out.append(v);
    return out;
}

static void push(QList<double> &list, double v, int max)
{
    list.append(v);
    while (list.size() > max)
        list.removeFirst();
}

QVariantList Performance::series(const QString &id, const QStringList &names, const QList<double> &now, bool record)
{
    QList<QList<double>> &hist = m_hist[id];
    hist.resize(names.size());
    QVariantList out;
    for (int i = 0; i < names.size(); ++i) {
        if (record)
            push(hist[i], now.value(i), kHistory);
        out.append(QVariantMap{{"name", names.at(i)}, {"values", toList(hist.at(i))}});
    }
    return out;
}

void Performance::update(const Snapshot &snap)
{
    const bool rec = !snap.first;
    const Machine &m = snap.machine;
    QVariantList devices;
    QSet<QString> seen;
    auto add = [&](QVariantMap d) {
        seen.insert(d.value("id").toString());
        devices.append(d);
    };

    int threads = 0;
    for (const Row &r : snap.rows)
        threads += r.proc.threads;
    add({{"id", "cpu"}, {"kind", "cpu"}, {"name", tr("Processor")}, {"model", m.cpuModel}, {"unit", "percent"},
         {"series", series("cpu", {tr("Use")}, {snap.cpu}, rec)}, {"value", snap.cpu},
         {"cores", int(snap.cores.size())}, {"mhz", m.mhz ? QVariant(*m.mhz) : QVariant()},
         {"tempC", snap.tempC ? QVariant(*snap.tempC) : QVariant()}, {"processes", int(snap.rows.size())},
         {"threads", threads}, {"uptime", m.uptime}});

    if (snap.memory) {
        const Memory &mem = *snap.memory;
        const double used = double(mem.total - qMin(mem.available, mem.total));
        const double swapUsed = double(mem.swapTotal - qMin(mem.swapFree, mem.swapTotal));
        const double pct = mem.total ? used / double(mem.total) * 100.0 : 0;
        const double swapPct = mem.swapTotal ? swapUsed / double(mem.swapTotal) * 100.0 : 0;
        add({{"id", "memory"}, {"kind", "memory"}, {"name", tr("Memory")}, {"unit", "percent"},
             {"series", series("memory", {tr("In use"), tr("Swap")}, {pct, swapPct}, rec)}, {"value", pct},
             {"used", used}, {"total", double(mem.total)}, {"available", double(mem.available)},
             {"swapUsed", swapUsed}, {"swapTotal", double(mem.swapTotal)}});
    }

    for (const Disk &d : m.disks) {
        const QString id = "disk:" + d.name;
        add({{"id", id}, {"kind", "disk"}, {"name", d.name}, {"model", d.model}, {"unit", "rate"},
             {"series", series(id, {tr("Read"), tr("Write")}, {d.readBps, d.writeBps}, rec)}, {"value", d.busy},
             {"busy", d.busy}, {"read", d.readBps}, {"write", d.writeBps}, {"size", double(d.size)},
             {"rotational", d.rotational}, {"readTotal", double(d.readTotal)}, {"writeTotal", double(d.writeTotal)}});
    }
    for (const Net &n : m.nets) {
        const QString id = "net:" + n.name;
        add({{"id", id}, {"kind", "net"}, {"name", n.name}, {"unit", "rate"}, {"wireless", n.wireless},
             {"series", series(id, {tr("Download"), tr("Upload")}, {n.rxBps, n.txBps}, rec)},
             {"value", n.rxBps + n.txBps}, {"rx", n.rxBps}, {"tx", n.txBps},
             {"rxTotal", double(n.rxTotal)}, {"txTotal", double(n.txTotal)}});
    }
    for (const Gpu &g : snap.gpus) {
        const QString id = "gpu:" + g.id;
        add({{"id", id}, {"kind", "gpu"}, {"name", snap.gpus.size() > 1 ? g.name : tr("Graphics card")},
             {"model", snap.gpus.size() > 1 ? tr("Graphics card") : g.name}, {"unit", "percent"}, {"series", series(id, {tr("Use")}, {g.busy}, rec)},
             {"value", g.busy}, {"vramUsed", double(g.vramUsed)}, {"vramTotal", double(g.vramTotal)},
             {"fromClients", g.fromClients}, {"asleep", g.asleep},
             {"tempC", g.tempC ? QVariant(*g.tempC) : QVariant()}});
    }
    if (m.psiCpu || m.psiMemory || m.psiIo) {
        add({{"id", "pressure"}, {"kind", "pressure"}, {"name", tr("Pressure")}, {"unit", "percent"},
             {"series", series("pressure", {tr("Processor"), tr("Memory"), tr("Disk")},
                               {m.psiCpu.value_or(0), m.psiMemory.value_or(0), m.psiIo.value_or(0)}, rec)},
             {"value", m.psiCpu.value_or(0)}, {"cpu", m.psiCpu.value_or(0)},
             {"memory", m.psiMemory.value_or(0)}, {"io", m.psiIo.value_or(0)}});
    }
    // A disk or adapter that went away takes its history with it.
    for (auto it = m_hist.begin(); it != m_hist.end();)
        it = seen.contains(it.key()) ? std::next(it) : m_hist.erase(it);
    m_devices = devices;

    m_coreHist.resize(snap.cores.size());
    m_cores.clear();
    for (int i = 0; i < snap.cores.size(); ++i) {
        if (rec)
            push(m_coreHist[i], snap.cores.at(i), kHistory);
        m_cores.append(QVariant(toList(m_coreHist.at(i))));
    }
    emit changed();
}

} // namespace uqtasks
