#include "system.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <cmath>
#include <unistd.h>

namespace uqtasks {

// hwmon drivers for the CPU package temperature, best first (the island's list).
static const char *const kSensors[] = {"k10temp", "coretemp", "zenpower", "cpu_thermal", "acpitz"};

double round1(double x) { return std::round(x * 10.0) / 10.0; }

static QByteArray slurp(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.read(1 << 20) : QByteArray();
}

std::optional<CpuStat> parseCpuStat(const QByteArray &text)
{
    CpuStat st;
    bool seenAll = false;
    for (const QByteArray &line : text.split('\n')) {
        if (!line.startsWith("cpu"))
            continue;
        const QList<QByteArray> f = line.simplified().split(' ');
        // user nice system idle iowait irq softirq steal (guest time is inside user and nice).
        QList<quint64> v;
        for (int i = 1; i < f.size() && v.size() < 8; ++i) {
            bool ok = false;
            const quint64 n = f.at(i).toULongLong(&ok);
            if (ok)
                v.append(n);
        }
        if (v.size() < 4)
            continue;
        quint64 total = 0;
        for (quint64 n : v)
            total += n;
        const quint64 idle = v.at(3) + v.value(4);
        const Times t{total > idle ? total - idle : 0, total};
        if (f.at(0) == "cpu") {
            st.all = t;
            seenAll = true;
        } else {
            st.cores.append(t);
        }
    }
    return seenAll ? std::optional<CpuStat>(st) : std::nullopt;
}

double busyPercent(const Times &a, const Times &b)
{
    if (b.total <= a.total)
        return 0;
    const quint64 dt = b.total - a.total;
    const quint64 db = qMin(b.busy > a.busy ? b.busy - a.busy : 0, dt);
    return round1(double(db) / double(dt) * 100.0);
}

std::optional<Memory> parseMeminfo(const QByteArray &text)
{
    Memory m;
    bool total = false, avail = false;
    for (const QByteArray &line : text.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon < 0)
            continue;
        const QByteArray key = line.left(colon);
        const quint64 bytes = line.mid(colon + 1).simplified().split(' ').value(0).toULongLong() * 1024;
        if (key == "MemTotal") {
            m.total = bytes;
            total = true;
        } else if (key == "MemAvailable") {
            m.available = bytes;
            avail = true;
        } else if (key == "SwapTotal") {
            m.swapTotal = bytes;
        } else if (key == "SwapFree") {
            m.swapFree = bytes;
        }
    }
    return total && avail ? std::optional<Memory>(m) : std::nullopt;
}

std::optional<Gpu> parseNvidia(const QByteArray &csv)
{
    std::optional<Gpu> best;
    for (const QByteArray &line : csv.split('\n')) {
        const QList<QByteArray> f = line.split(',');
        if (f.size() < 5 || f.at(0).trimmed().isEmpty())
            continue;
        const auto num = [](const QByteArray &s) -> std::optional<double> {
            bool ok = false;
            const double v = s.trimmed().toDouble(&ok);
            return ok && std::isfinite(v) && v >= 0 ? std::optional<double>(v) : std::nullopt;
        };
        const auto busy = num(f.at(1));
        if (!busy)
            continue;
        const auto mib = [&](const QByteArray &s) { return quint64(num(s).value_or(0) * 1024 * 1024); };
        Gpu g;
        g.name = QString::fromUtf8(f.at(0).trimmed()).left(48);
        g.busy = round1(qMin(*busy, 100.0));
        g.vramUsed = mib(f.at(2));
        g.vramTotal = mib(f.at(3));
        if (const auto t = num(f.at(4)))
            g.tempC = round1(*t);
        if (!best || g.busy > best->busy)
            best = g;
    }
    return best;
}

std::optional<double> readTemp(const QString &path)
{
    bool ok = false;
    const qint64 milli = slurp(path).trimmed().toLongLong(&ok);
    return ok ? std::optional<double>(round1(double(milli) / 1000.0)) : std::nullopt;
}

std::optional<Gpu> readAmd(const QString &sysRoot)
{
    QDir drm(sysRoot + QLatin1String("/class/drm"));
    QStringList cards;
    for (const QString &n : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        bool ok = false;
        if (n.startsWith(QLatin1String("card")) && (n.mid(4).toUInt(&ok), ok))
            cards.append(n);
    }
    cards.sort();
    for (const QString &card : cards) {
        const QString dev = drm.filePath(card) + QLatin1String("/device/");
        bool ok = false;
        const double busy = slurp(dev + QLatin1String("gpu_busy_percent")).trimmed().toDouble(&ok);
        if (!ok)
            continue;
        Gpu g;
        g.busy = round1(qBound(0.0, busy, 100.0));
        g.vramUsed = slurp(dev + QLatin1String("mem_info_vram_used")).trimmed().toULongLong();
        g.vramTotal = slurp(dev + QLatin1String("mem_info_vram_total")).trimmed().toULongLong();
        const QString name = QString::fromUtf8(slurp(dev + QLatin1String("product_name")).trimmed()).left(48);
        g.name = name.isEmpty() ? QStringLiteral("AMD graphics") : name;
        const QDir hw(dev + QLatin1String("hwmon"));
        for (const QString &h : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if ((g.tempC = readTemp(hw.filePath(h) + QLatin1String("/temp1_input"))))
                break;
        }
        return g;
    }
    return std::nullopt;
}

std::optional<Gpu> readDrmCard(const QString &sysRoot)
{
    QDir drm(sysRoot + QLatin1String("/class/drm"));
    QStringList cards;
    for (const QString &n : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        bool ok = false;
        if (n.startsWith(QLatin1String("card")) && (n.mid(4).toUInt(&ok), ok))
            cards.append(n);
    }
    cards.sort();
    for (const QString &card : cards) {
        const QString dev = drm.filePath(card) + QLatin1String("/device");
        const QString driver = QFileInfo(QFileInfo(dev + QLatin1String("/driver")).canonicalFilePath()).fileName();
        // Screens only (simpledrm, virtual outputs) and NVIDIA's own driver have no clients to add up.
        static const QStringList none = {QStringLiteral("nvidia"), QStringLiteral("simple-framebuffer"),
                                         QStringLiteral("vkms"), QStringLiteral("evdi")};
        if (driver.isEmpty() || none.contains(driver))
            continue;
        Gpu g;
        g.fromClients = true;
        const QString pdev = QFileInfo(QFileInfo(dev).canonicalFilePath()).fileName();
        if (pdev.count(u':') == 2)
            g.pdev = pdev;
        const QByteArray vendor = slurp(dev + QLatin1String("/vendor")).trimmed();
        if (vendor == "0x8086")
            g.name = QStringLiteral("Intel graphics");
        else if (vendor == "0x10de")
            g.name = QStringLiteral("NVIDIA graphics (%1)").arg(driver);
        else if (vendor == "0x1002")
            g.name = QStringLiteral("AMD graphics");
        else
            g.name = QStringLiteral("Graphics (%1)").arg(driver);
        const QDir hw(dev + QLatin1String("/hwmon"));
        for (const QString &h : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if ((g.tempC = readTemp(hw.filePath(h) + QLatin1String("/temp1_input"))))
                break;
        }
        return g;
    }
    return std::nullopt;
}

QString findSensor(const QString &sysRoot)
{
    const QDir hw(sysRoot + QLatin1String("/class/hwmon"));
    int bestRank = 1000;
    QString best;
    for (const QString &d : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        const QByteArray name = slurp(hw.filePath(d) + QLatin1String("/name")).trimmed();
        int rank = -1;
        for (int i = 0; i < int(std::size(kSensors)); ++i)
            if (name == kSensors[i])
                rank = i;
        if (rank < 0 || rank >= bestRank)
            continue;
        int lowest = INT_MAX;
        for (const QString &f : QDir(hw.filePath(d)).entryList({QStringLiteral("temp*_input")}, QDir::Files)) {
            bool ok = false;
            const int n = f.mid(4, f.size() - 10).toInt(&ok);
            if (ok && n < lowest)
                lowest = n;
        }
        if (lowest == INT_MAX)
            continue;
        bestRank = rank;
        best = hw.filePath(d) + QStringLiteral("/temp%1_input").arg(lowest);
    }
    return best;
}

System::System(QString procRoot, QString sysRoot) : m_proc(std::move(procRoot)), m_sys(std::move(sysRoot)) {}

std::optional<CpuStat> System::cpu() const { return parseCpuStat(slurp(m_proc + QLatin1String("/stat"))); }

std::optional<Memory> System::memory() const { return parseMeminfo(slurp(m_proc + QLatin1String("/meminfo"))); }

std::optional<double> System::temperature()
{
    if (!m_sensorLooked) {
        m_sensor = findSensor(m_sys);
        m_sensorLooked = true;
    }
    return m_sensor.isEmpty() ? std::nullopt : readTemp(m_sensor);
}

std::optional<Gpu> System::gpu() const
{
    if (auto amd = readAmd(m_sys))
        return amd;
    if (!QFile::exists(m_proc + QLatin1String("/driver/nvidia")))
        return readDrmCard(m_sys);
    QProcess smi;
    smi.setStandardInputFile(QProcess::nullDevice());
    smi.setStandardErrorFile(QProcess::nullDevice());
    smi.start(QStringLiteral("nvidia-smi"),
              {QStringLiteral("--query-gpu=name,utilization.gpu,memory.used,memory.total,temperature.gpu"),
               QStringLiteral("--format=csv,noheader,nounits")});
    // A wedged driver never holds the window.
    if (!smi.waitForFinished(1500)) {
        smi.kill();
        smi.waitForFinished(200);
        return std::nullopt;
    }
    if (auto nv = smi.exitCode() == 0 ? parseNvidia(smi.readAllStandardOutput()) : std::nullopt)
        return nv;
    return readDrmCard(m_sys);
}

double System::hz()
{
    static const double v = [] { const long t = sysconf(_SC_CLK_TCK); return t > 0 ? double(t) : 100.0; }();
    return v;
}

quint64 System::pageSize()
{
    static const quint64 v = [] { const long p = sysconf(_SC_PAGESIZE); return p > 0 ? quint64(p) : 4096; }();
    return v;
}

} // namespace uqtasks
