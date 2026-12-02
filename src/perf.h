// The Performance view's readings beyond the meters: disks (/proc/diskstats and /sys/block),
// network adapters (/proc/net/dev and /sys/class/net), the processor's model and clock, uptime,
// and pressure (PSI "some avg10", the numbers scdr reacts to). Rates come from the change since
// the previous read, so the first read has none.
#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <optional>

namespace uqtasks {

struct DiskCounters {
    QString name;
    quint64 readSectors = 0;
    quint64 writeSectors = 0;
    quint64 ioMs = 0;   // time spent doing I/O
};

struct NetCounters {
    QString name;
    quint64 rx = 0;
    quint64 tx = 0;
};

struct Disk {
    QString name;
    QString model;
    quint64 size = 0;          // bytes
    bool rotational = false;
    double readBps = 0;
    double writeBps = 0;
    double busy = 0;           // percent of the time doing I/O
    quint64 readTotal = 0;     // bytes since boot
    quint64 writeTotal = 0;
};

struct Net {
    QString name;
    bool wireless = false;
    double rxBps = 0;
    double txBps = 0;
    quint64 rxTotal = 0;
    quint64 txTotal = 0;
};

struct Machine {
    QString cpuModel;
    std::optional<double> mhz;   // the cores' average clock
    double uptime = 0;           // seconds
    QList<Disk> disks;
    QList<Net> nets;
    std::optional<double> psiCpu, psiMemory, psiIo;
};

/// Every line of /proc/diskstats.
QList<DiskCounters> parseDiskstats(const QByteArray &text);
/// Every adapter in /proc/net/dev but loopback.
QList<NetCounters> parseNetDev(const QByteArray &text);
/// The `some avg10` of a /proc/pressure file.
std::optional<double> parsePressure(const QByteArray &text);
/// The processor's name from /proc/cpuinfo ("model name", else "Hardware" or "Processor").
QString parseCpuModel(const QByteArray &text);
/// Whether a block device is one to show: not a loop, ram, zram or device-mapper device.
bool showDisk(const QString &name);

class PerfReader {
public:
    explicit PerfReader(QString procRoot = QStringLiteral("/proc"), QString sysRoot = QStringLiteral("/sys"));
    /// Reads again; rates are over `seconds` since the last read (0: no rates).
    Machine read(double seconds);

private:
    QString m_proc;
    QString m_sys;
    QString m_model;
    QHash<QString, DiskCounters> m_disks;
    QHash<QString, NetCounters> m_nets;
};

} // namespace uqtasks
