// Every graphics card of the machine, by its bus address: AMD's own numbers from sysfs, NVIDIA's
// driver through nvidia-smi, and any other card (Intel, nouveau, the ARM boards) by name, its use
// added up from the programs on it (gpuuse.h). A laptop with two cards shows both: the desktop
// usually draws on the built-in one. The same sources as uQ's system monitor island (uqctl's
// bridge/sysmon/gpu.rs), so the two agree.
#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <optional>

namespace uqtasks {

struct Gpu {
    QString id;        // its bus address ("0000:01:00.0"), else its name under /sys/class/drm
    QString name;
    double busy = 0;   // percent
    quint64 vramUsed = 0;
    quint64 vramTotal = 0;
    std::optional<double> tempC;
    // A card that keeps no busy number itself: the sampler fills `busy` and `vramUsed` from the
    // programs using it. `pdev` is its bus address, "" when unknown.
    bool fromClients = false;
    QString pdev;
    bool asleep = false;   // powered off until something needs it: not read, which would wake it
};

/// A process's use of the NVIDIA cards, from nvidia-smi pmon.
struct NvidiaUse {
    double busy = 0;   // percent of the busiest engine (3D and compute, encoder, decoder...)
    quint64 vram = 0;
};

/// nvidia-smi's CSV (pci.bus_id, name, utilization.gpu, memory.used, memory.total,
/// temperature.gpu; MiB; `[N/A]` where a card says nothing). Cards without a use are left out.
QList<Gpu> parseNvidia(const QByteArray &csv);
/// `nvidia-smi pmon -c 1 -s um`, by process. Columns go by their headings: drivers add some.
QHash<int, NvidiaUse> parsePmon(const QByteArray &text);
/// The cards under `<sysRoot>/class/drm`, by address. Not NVIDIA's own driver (nvidia-smi reads
/// it) and not plain screens (simpledrm, virtual outputs).
QList<Gpu> readDrmCards(const QString &sysRoot);
/// Two cards of one name become "AMD graphics 1" and "AMD graphics 2".
void nameApart(QList<Gpu> *cards);

class Cards {
public:
    Cards(QString procRoot, QString sysRoot) : m_proc(std::move(procRoot)), m_sys(std::move(sysRoot)) {}
    /// Every card, the built-in one first. nvidia-smi gets at most 1.5 s, and is not started
    /// while every NVIDIA card is asleep.
    QList<Gpu> read();
    /// The NVIDIA cards' use by process, after read(): empty when nothing is on them.
    QHash<int, NvidiaUse> nvidiaApps() const;

private:
    QString m_proc;
    QString m_sys;
    QHash<QString, QString> m_names;   // NVIDIA cards seen awake, by address
    bool m_nvidiaUsed = false;
};

} // namespace uqtasks
