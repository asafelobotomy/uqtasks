// The whole machine's readings for the meters at the top: processor (overall and per core) from
// /proc/stat deltas, memory and swap from /proc/meminfo, and the CPU temperature from hwmon. The
// same sources and sensor order as uQ's system monitor island (uqctl's bridge/sysmon.rs), so the
// two agree. The graphics cards are in cards.h.
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <optional>

namespace uqtasks {

struct Times {
    quint64 busy = 0;
    quint64 total = 0;
};

struct CpuStat {
    Times all;
    QList<Times> cores;
};

struct Memory {
    quint64 total = 0;
    quint64 available = 0;
    quint64 swapTotal = 0;
    quint64 swapFree = 0;
};

/// The `cpu` lines of /proc/stat; nothing without the overall line.
std::optional<CpuStat> parseCpuStat(const QByteArray &text);
/// Percent busy between two readings of one line, to one decimal.
double busyPercent(const Times &a, const Times &b);
/// MemTotal, MemAvailable, SwapTotal and SwapFree in bytes; nothing without the first two.
std::optional<Memory> parseMeminfo(const QByteArray &text);
/// The `temp*_input` of the best known CPU sensor under `<sysRoot>/class/hwmon`, "" for none.
QString findSensor(const QString &sysRoot);
/// A hwmon reading (millidegrees) in degrees, to one decimal.
std::optional<double> readTemp(const QString &path);

/// Reads the machine at `procRoot`/`sysRoot` (fixtures in tests).
class System {
public:
    explicit System(QString procRoot = QStringLiteral("/proc"), QString sysRoot = QStringLiteral("/sys"));
    std::optional<CpuStat> cpu() const;
    std::optional<Memory> memory() const;
    std::optional<double> temperature();
    /// Clock ticks per second of /proc times, and the number of processors.
    static double hz();
    static quint64 pageSize();

private:
    QString m_proc;
    QString m_sys;
    QString m_sensor;
    bool m_sensorLooked = false;
};

double round1(double x);

} // namespace uqtasks
