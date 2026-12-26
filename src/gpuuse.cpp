#include "gpuuse.h"

#include <QDir>
#include <QFile>
#include <QSet>

namespace uqtasks {

static quint64 bytesOf(const QByteArray &value)
{
    const QList<QByteArray> f = value.simplified().split(' ');
    const quint64 n = f.value(0).toULongLong();
    const QByteArray unit = f.value(1);
    if (unit == "KiB")
        return n * 1024;
    if (unit == "MiB")
        return n * 1024 * 1024;
    if (unit == "GiB")
        return n * 1024 * 1024 * 1024;
    return n;
}

DrmClient parseFdinfo(const QByteArray &text)
{
    DrmClient c;
    bool hasId = false;
    quint64 resident = 0, legacy = 0, local = 0, shared = 0;
    bool hasResident = false;
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon < 0 || !line.startsWith("drm-"))
            continue;
        const QByteArray key = line.left(colon);
        const QByteArray value = line.mid(colon + 1).trimmed();
        if (key == "drm-driver") {
            c.driver = QString::fromUtf8(value);
        } else if (key == "drm-pdev") {
            c.pdev = QString::fromUtf8(value);
        } else if (key.startsWith("drm-total-cycles-")) {
            c.totalCycles.insert(QString::fromUtf8(key.mid(17)), value.toULongLong());
        } else if (key.startsWith("drm-cycles-")) {
            c.cycles.insert(QString::fromUtf8(key.mid(11)), value.toULongLong());
        } else if (key == "drm-client-id") {
            bool ok = false;
            c.clientId = value.toULongLong(&ok);
            hasId = ok;
        } else if (key.startsWith("drm-engine-") && !key.startsWith("drm-engine-capacity-")) {
            if (value.endsWith(" ns"))
                c.engineNs.insert(QString::fromUtf8(key.mid(11)), value.chopped(3).trimmed().toULongLong());
        } else if (key == "drm-resident-vram") {
            resident = bytesOf(value);
            hasResident = true;
        } else if (key == "drm-memory-vram") {
            legacy = bytesOf(value);
        } else if (key.startsWith("drm-resident-local")) {
            local += bytesOf(value);    // Intel's separate cards: their own memory
        } else if (key.startsWith("drm-resident-")) {
            shared += bytesOf(value);   // built-in graphics: RAM held for the card
        }
    }
    c.vram = hasResident ? resident : legacy ? legacy : local ? local : shared;
    c.valid = hasId && !c.driver.isEmpty();
    return c;
}

GpuUse readGpuUse(const QString &procRoot, int pid)
{
    GpuUse use;
    const QString base = procRoot + u'/' + QString::number(pid);
    const QDir fds(base + QLatin1String("/fd"));
    QSet<quint64> seen;
    for (const QString &fd : fds.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System)) {
        if (!QFile::symLinkTarget(fds.filePath(fd)).startsWith(QLatin1String("/dev/dri/")))
            continue;
        QFile info(base + QLatin1String("/fdinfo/") + fd);
        if (!info.open(QIODevice::ReadOnly))
            continue;
        const DrmClient c = parseFdinfo(info.read(16384));
        if (!c.valid || seen.contains(c.clientId))
            continue;
        seen.insert(c.clientId);
        use.any = true;
        use.vram += c.vram;
        for (auto it = c.engineNs.cbegin(); it != c.engineNs.cend(); ++it)
            use.engineNs[it.key()] += it.value();
        for (auto it = c.cycles.cbegin(); it != c.cycles.cend(); ++it)
            use.cycles[it.key()] += it.value();
        for (auto it = c.totalCycles.cbegin(); it != c.totalCycles.cend(); ++it)
            use.totalCycles[it.key()] = qMax(use.totalCycles.value(it.key()), it.value());
        use.clients.insert(c.clientId, c);
    }
    return use;
}

// The busiest of: time engines against the wall clock, cycle engines against their own clock.
static double busiest(const QHash<QString, quint64> &ns, const QHash<QString, quint64> &cycles,
                      const QHash<QString, quint64> &total, quint64 elapsedNs)
{
    double best = 0;
    for (auto it = ns.cbegin(); it != ns.cend(); ++it)
        best = qMax(best, double(it.value()) / double(elapsedNs));
    for (auto it = cycles.cbegin(); it != cycles.cend(); ++it) {
        const quint64 of = total.value(it.key());
        if (of > 0)
            best = qMax(best, double(it.value()) / double(of));
    }
    return qBound(0.0, best * 100.0, 100.0);
}

// What `now` gained over `was`, per name; a name `was` lacks gains nothing yet.
static void gains(const QHash<QString, quint64> &was, const QHash<QString, quint64> &now,
                  QHash<QString, quint64> *sum, bool highest = false)
{
    for (auto it = now.cbegin(); it != now.cend(); ++it) {
        const auto old = was.constFind(it.key());
        if (old == was.cend() || it.value() <= *old)
            continue;
        quint64 &slot = (*sum)[it.key()];
        slot = highest ? qMax(slot, it.value() - *old) : slot + (it.value() - *old);
    }
}

double gpuPercent(const GpuUse &before, const GpuUse &now, quint64 elapsedNs)
{
    if (elapsedNs == 0 || !before.any || !now.any)
        return 0;
    QHash<QString, quint64> ns, cycles, total;
    gains(before.engineNs, now.engineNs, &ns);
    gains(before.cycles, now.cycles, &cycles);
    gains(before.totalCycles, now.totalCycles, &total, true);
    return busiest(ns, cycles, total, elapsedNs);
}

CardUse cardBusy(const QHash<quint64, DrmClient> &before, const QHash<quint64, DrmClient> &now,
                 quint64 elapsedNs, const QString &pdev)
{
    CardUse use;
    QHash<QString, quint64> ns, cycles, total;
    for (auto it = now.cbegin(); it != now.cend(); ++it) {
        const DrmClient &c = it.value();
        if (!pdev.isEmpty() && !c.pdev.isEmpty() && c.pdev != pdev)
            continue;
        use.any = true;
        use.vram += c.vram;
        const auto old = before.constFind(it.key());
        if (old == before.cend())
            continue;
        gains(old->engineNs, c.engineNs, &ns);
        gains(old->cycles, c.cycles, &cycles);
        gains(old->totalCycles, c.totalCycles, &total, true);
    }
    if (elapsedNs > 0)
        use.busy = busiest(ns, cycles, total, elapsedNs);
    return use;
}

} // namespace uqtasks
