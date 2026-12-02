#include "perf.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace uqtasks {

static QByteArray slurp(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

static QString firstLine(const QString &path)
{
    return QString::fromUtf8(slurp(path)).section(u'\n', 0, 0).trimmed();
}

QList<DiskCounters> parseDiskstats(const QByteArray &text)
{
    QList<DiskCounters> out;
    for (const QByteArray &line : text.split('\n')) {
        const QList<QByteArray> f = line.simplified().split(' ');
        // major minor name reads merged sectors ms writes merged sectors ms in-flight io-ms ...
        if (f.size() < 13)
            continue;
        DiskCounters d;
        d.name = QString::fromUtf8(f.at(2));
        d.readSectors = f.at(5).toULongLong();
        d.writeSectors = f.at(9).toULongLong();
        d.ioMs = f.at(12).toULongLong();
        out.append(d);
    }
    return out;
}

QList<NetCounters> parseNetDev(const QByteArray &text)
{
    QList<NetCounters> out;
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QString name = QString::fromUtf8(line.left(colon).trimmed());
        const QList<QByteArray> f = line.mid(colon + 1).simplified().split(' ');
        if (name.isEmpty() || name == u"lo" || f.size() < 9)
            continue;
        out.append({name, f.at(0).toULongLong(), f.at(8).toULongLong()});
    }
    return out;
}

std::optional<double> parsePressure(const QByteArray &text)
{
    for (const QByteArray &line : text.split('\n')) {
        if (!line.startsWith("some "))
            continue;
        for (const QByteArray &part : line.split(' ')) {
            if (part.startsWith("avg10=")) {
                bool ok = false;
                const double v = part.mid(6).toDouble(&ok);
                if (ok)
                    return v;
            }
        }
    }
    return std::nullopt;
}

QString parseCpuModel(const QByteArray &text)
{
    QString fallback;
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QByteArray key = line.left(colon).trimmed();
        const QString value = QString::fromUtf8(line.mid(colon + 1).trimmed());
        if (value.isEmpty())
            continue;
        if (key == "model name")
            return value.simplified();
        if ((key == "Hardware" || key == "Processor") && fallback.isEmpty())
            fallback = value.simplified();
    }
    return fallback;
}

bool showDisk(const QString &name)
{
    static const char *const hidden[] = {"loop", "ram", "zram", "dm-", "sr", "fd"};
    for (const char *h : hidden)
        if (name.startsWith(QLatin1String(h)))
            return false;
    return !name.isEmpty();
}

PerfReader::PerfReader(QString procRoot, QString sysRoot) : m_proc(std::move(procRoot)), m_sys(std::move(sysRoot)) {}

Machine PerfReader::read(double seconds)
{
    Machine m;
    if (m_model.isEmpty())
        m_model = parseCpuModel(slurp(m_proc + "/cpuinfo"));
    m.cpuModel = m_model;
    m.uptime = QString::fromUtf8(slurp(m_proc + "/uptime")).section(u' ', 0, 0).toDouble();

    double khz = 0;
    int clocks = 0;
    const QDir cpus(m_sys + "/devices/system/cpu");
    for (const QString &cpu : cpus.entryList({"cpu[0-9]*"}, QDir::Dirs)) {
        bool ok = false;
        const double v = firstLine(cpus.filePath(cpu + "/cpufreq/scaling_cur_freq")).toDouble(&ok);
        if (ok && v > 0) {
            khz += v;
            ++clocks;
        }
    }
    if (clocks > 0)
        m.mhz = khz / clocks / 1000.0;

    m.psiCpu = parsePressure(slurp(m_proc + "/pressure/cpu"));
    m.psiMemory = parsePressure(slurp(m_proc + "/pressure/memory"));
    m.psiIo = parsePressure(slurp(m_proc + "/pressure/io"));

    QHash<QString, DiskCounters> disks;
    for (const DiskCounters &c : parseDiskstats(slurp(m_proc + "/diskstats"))) {
        const QString block = m_sys + "/block/" + c.name;
        if (!showDisk(c.name) || !QFileInfo(block).isDir())
            continue;   // partitions live under their disk, not in /sys/block
        Disk d;
        d.name = c.name;
        d.model = firstLine(block + "/device/model");
        d.size = firstLine(block + "/size").toULongLong() * 512;
        if (d.size == 0)
            continue;
        d.rotational = firstLine(block + "/queue/rotational") == u"1";
        d.readTotal = c.readSectors * 512;
        d.writeTotal = c.writeSectors * 512;
        const auto last = m_disks.constFind(c.name);
        if (seconds > 0 && last != m_disks.constEnd()) {
            d.readBps = double(c.readSectors - qMin(c.readSectors, last->readSectors)) * 512 / seconds;
            d.writeBps = double(c.writeSectors - qMin(c.writeSectors, last->writeSectors)) * 512 / seconds;
            d.busy = qBound(0.0, double(c.ioMs - qMin(c.ioMs, last->ioMs)) / (seconds * 10.0), 100.0);
        }
        disks.insert(c.name, c);
        m.disks.append(d);
    }
    m_disks = disks;

    QHash<QString, NetCounters> nets;
    const QList<NetCounters> counters = parseNetDev(slurp(m_proc + "/net/dev"));
    // Adapters with hardware behind them; virtual ones (bridges, veth, VPN tunnels) only when
    // there is no other.
    bool anyReal = false;
    for (const NetCounters &c : counters)
        anyReal = anyReal || QFileInfo::exists(m_sys + "/class/net/" + c.name + "/device");
    for (const NetCounters &c : counters) {
        const QString dir = m_sys + "/class/net/" + c.name;
        if (anyReal && !QFileInfo::exists(dir + "/device"))
            continue;
        Net n;
        n.name = c.name;
        n.wireless = QFileInfo::exists(dir + "/wireless") || QFileInfo::exists(dir + "/phy80211");
        n.rxTotal = c.rx;
        n.txTotal = c.tx;
        const auto last = m_nets.constFind(c.name);
        if (seconds > 0 && last != m_nets.constEnd()) {
            n.rxBps = double(c.rx - qMin(c.rx, last->rx)) / seconds;
            n.txBps = double(c.tx - qMin(c.tx, last->tx)) / seconds;
        }
        nets.insert(c.name, c);
        m.nets.append(n);
    }
    m_nets = nets;
    return m;
}

} // namespace uqtasks
