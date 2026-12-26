// The whole machine's readings for the meters at the top: processor (overall and per core) from
// /proc/stat deltas, memory and swap from /proc/meminfo, the CPU temperature from hwmon, and the
// graphics card (AMD from sysfs, NVIDIA through nvidia-smi). The same sources, sensor order and
// nvidia-smi query as uQ's system monitor island (uqctl's bridge/sysmon.rs), so the two agree.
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

struct Gpu {
    QString name;
    double busy = 0;   // percent
    quint64 vramUsed = 0;
    quint64 vramTotal = 0;
    std::optional<double> tempC;
    // A card that keeps no busy number itself (readDrmCard): the sampler fills `busy` and
    // `vramUsed` from the programs using it. `pdev` is its bus address, "" when unknown.
    bool fromClients = false;
    QString pdev;
};

/// The `cpu` lines of /proc/stat; nothing without the overall line.
std::optional<CpuStat> parseCpuStat(const QByteArray &text);
/// Percent busy between two readings of one line, to one decimal.
double busyPercent(const Times &a, const Times &b);
/// MemTotal, MemAvailable, SwapTotal and SwapFree in bytes; nothing without the first two.
std::optional<Memory> parseMeminfo(const QByteArray &text);
/// The busiest card in nvidia-smi's CSV (name, utilization.gpu, memory.used, memory.total,
/// temperature.gpu; MiB; `[N/A]` where a card says nothing).
std::optional<Gpu> parseNvidia(const QByteArray &csv);
/// The first AMD card under `<sysRoot>/class/drm/cardN/device` with gpu_busy_percent.
std::optional<Gpu> readAmd(const QString &sysRoot);
/// The first other card under `<sysRoot>/class/drm` (Intel, nouveau, the ARM boards), by name
/// only: its driver tells no total, so `fromClients` is set. Not NVIDIA's own driver, which
/// tells nothing per program either.
std::optional<Gpu> readDrmCard(const QString &sysRoot);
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
    /// AMD from sysfs, else NVIDIA when its driver is loaded (nvidia-smi, at most 1.5 s).
    std::optional<Gpu> gpu() const;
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
