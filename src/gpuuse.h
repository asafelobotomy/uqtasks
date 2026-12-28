// A process's graphics card use, from the kernel's DRM usage stats: each open /dev/dri file has
// an fdinfo with `drm-client-id`, `drm-engine-<name>: <ns> ns` (time the card spent on it) and
// video memory (`drm-resident-vram`, older `drm-memory-vram`). amdgpu, i915, nouveau, panfrost,
// msm and v3d report it; NVIDIA's own driver does not: its numbers come from nvidia-smi (cards.h).
// Intel's xe counts `drm-cycles-<name>` against `drm-total-cycles-<name>` instead of time.
// Only the person's own processes can be read. A card with no busy number of its own (Intel,
// nouveau, the ARM boards) gets one from the sum of its clients: cardBusy().
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>

namespace uqtasks {

struct DrmClient {
    QString driver;
    QString pdev;                       // the card's bus address (drm-pdev), "" when not given
    quint64 clientId = 0;
    QHash<QString, quint64> engineNs;   // engine name -> busy ns since the client opened
    QHash<QString, quint64> cycles;     // xe: engine class -> cycles this client ran
    QHash<QString, quint64> totalCycles; // xe: engine class -> cycles the class could have run
    quint64 vram = 0;                   // bytes: the card's own memory, else what it holds of RAM
    bool valid = false;
};

/// One fdinfo file; `valid` only when it names a DRM client.
DrmClient parseFdinfo(const QByteArray &text);

struct GpuUse {
    QHash<QString, quint64> engineNs;   // summed over the process's clients
    QHash<QString, quint64> cycles;
    QHash<QString, quint64> totalCycles; // not summed: the same clock for every client
    quint64 vram = 0;
    bool any = false;
    QHash<quint64, DrmClient> clients;  // by client id, for the card's own total
};

/// Every DRM client of `<procRoot>/<pid>` (each client counted once).
GpuUse readGpuUse(const QString &procRoot, int pid);

/// The busiest engine's share of `elapsedNs` between two readings, in percent (0 to 100).
double gpuPercent(const GpuUse &before, const GpuUse &now, quint64 elapsedNs);

/// A card's use from its clients' two readings (each client once, whoever holds it): the busiest
/// engine's share of `elapsedNs` in percent, and the memory they hold. `pdev` picks the card;
/// clients that name no card count for any.
struct CardUse {
    double busy = 0;
    quint64 vram = 0;
    bool any = false;
};
CardUse cardBusy(const QHash<quint64, DrmClient> &before, const QHash<quint64, DrmClient> &now,
                 quint64 elapsedNs, const QString &pdev);

} // namespace uqtasks
