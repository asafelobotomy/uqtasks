// A process's graphics card use, from the kernel's DRM usage stats: each open /dev/dri file has
// an fdinfo with `drm-client-id`, `drm-engine-<name>: <ns> ns` (time the card spent on it) and
// video memory (`drm-resident-vram`, older `drm-memory-vram`). amdgpu, i915, nouveau, panfrost,
// msm and v3d report it; NVIDIA's own driver does not, so those show no per-process number.
// Only the person's own processes can be read.
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>

namespace uqtasks {

struct DrmClient {
    QString driver;
    quint64 clientId = 0;
    QHash<QString, quint64> engineNs;   // engine name -> busy ns since the client opened
    quint64 vram = 0;                   // bytes
    bool valid = false;
};

/// One fdinfo file; `valid` only when it names a DRM client.
DrmClient parseFdinfo(const QByteArray &text);

struct GpuUse {
    QHash<QString, quint64> engineNs;   // summed over the process's clients
    quint64 vram = 0;
    bool any = false;
};

/// Every DRM client of `<procRoot>/<pid>` (each client counted once).
GpuUse readGpuUse(const QString &procRoot, int pid);

/// The busiest engine's share of `elapsedNs` between two readings, in percent (0 to 100).
double gpuPercent(const GpuUse &before, const GpuUse &now, quint64 elapsedNs);

} // namespace uqtasks
