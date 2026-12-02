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
    quint64 resident = 0, legacy = 0;
    bool hasResident = false;
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon < 0 || !line.startsWith("drm-"))
            continue;
        const QByteArray key = line.left(colon);
        const QByteArray value = line.mid(colon + 1).trimmed();
        if (key == "drm-driver") {
            c.driver = QString::fromUtf8(value);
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
        }
    }
    c.vram = hasResident ? resident : legacy;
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
    }
    return use;
}

double gpuPercent(const GpuUse &before, const GpuUse &now, quint64 elapsedNs)
{
    if (elapsedNs == 0 || !before.any || !now.any)
        return 0;
    quint64 best = 0;
    for (auto it = now.engineNs.cbegin(); it != now.engineNs.cend(); ++it) {
        const quint64 was = before.engineNs.value(it.key(), it.value());
        if (it.value() > was)
            best = qMax(best, it.value() - was);
    }
    return qBound(0.0, double(best) / double(elapsedNs) * 100.0, 100.0);
}

} // namespace uqtasks
