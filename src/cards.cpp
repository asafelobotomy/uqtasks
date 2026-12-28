#include "cards.h"

#include "system.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <algorithm>
#include <cmath>

namespace uqtasks {

/// Video memory an NVIDIA card holds with no program on it stays well under this.
static constexpr quint64 kIdleVram = quint64(16) << 20;

static QByteArray slurp(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.read(1 << 16).trimmed() : QByteArray();
}

static std::optional<double> number(const QByteArray &s)
{
    bool ok = false;
    const double v = s.trimmed().toDouble(&ok);
    return ok && std::isfinite(v) && v >= 0 ? std::optional<double>(v) : std::nullopt;
}

static quint64 mib(const QByteArray &s) { return quint64(number(s).value_or(0) * 1024 * 1024); }

// nvidia-smi writes the address with eight digits in front, the kernel with four.
static QString busAddress(const QByteArray &smi)
{
    const QString a = QString::fromLatin1(smi.trimmed()).toLower();
    return a.size() == 16 && a.startsWith(QLatin1String("0000")) ? a.mid(4) : a;
}

static bool suspended(const QString &device)
{
    return slurp(device + QLatin1String("/power/runtime_status")) == "suspended";
}

QList<Gpu> parseNvidia(const QByteArray &csv)
{
    QList<Gpu> cards;
    for (const QByteArray &line : csv.split('\n')) {
        const QList<QByteArray> f = line.split(',');
        if (f.size() < 6 || f.at(1).trimmed().isEmpty())
            continue;
        const auto busy = number(f.at(2));
        if (!busy)
            continue;
        Gpu g;
        g.id = g.pdev = busAddress(f.at(0));
        g.name = QString::fromUtf8(f.at(1).trimmed()).left(48);
        g.busy = round1(qMin(*busy, 100.0));
        g.vramUsed = mib(f.at(3));
        g.vramTotal = mib(f.at(4));
        if (const auto t = number(f.at(5)))
            g.tempC = round1(*t);
        cards.append(g);
    }
    return cards;
}

QHash<int, NvidiaUse> parsePmon(const QByteArray &text)
{
    static const QList<QByteArray> engines = {"sm", "enc", "dec", "jpg", "ofa"};
    QHash<int, NvidiaUse> apps;
    QList<QByteArray> columns;
    for (const QByteArray &raw : text.split('\n')) {
        const QByteArray line = raw.simplified();
        if (line.startsWith('#')) {
            // The first of the two heading lines names the columns, the second their units.
            if (columns.isEmpty())
                columns = line.mid(1).trimmed().split(' ');
            continue;
        }
        const QList<QByteArray> f = line.split(' ');
        const auto at = [&](const QByteArray &name) { return f.value(columns.indexOf(name)); };
        bool ok = false;
        const int pid = columns.contains("pid") ? at("pid").toInt(&ok) : 0;
        if (!ok || pid <= 0)
            continue;
        double busy = 0;
        for (const QByteArray &e : engines)
            if (columns.contains(e))
                busy = qMax(busy, number(at(e)).value_or(0));
        // One line for each card the process is on.
        NvidiaUse &use = apps[pid];
        use.busy = qMax(use.busy, qMin(busy, 100.0));
        if (columns.contains("fb"))
            use.vram += mib(at("fb"));
    }
    return apps;
}

static std::optional<Gpu> readDrmCard(const QString &card)
{
    const QString dev = card + QLatin1String("/device");
    const QString driver = QFileInfo(QFileInfo(dev + QLatin1String("/driver")).canonicalFilePath()).fileName();
    static const QStringList none = {QStringLiteral("nvidia"), QStringLiteral("simple-framebuffer"),
                                     QStringLiteral("vkms"), QStringLiteral("evdi")};
    const QString amdUse = dev + QLatin1String("/gpu_busy_percent");
    const bool amd = QFile::exists(amdUse);
    if (none.contains(driver) || (driver.isEmpty() && !amd))
        return std::nullopt;
    Gpu g;
    const QString address = QFileInfo(QFileInfo(dev).canonicalFilePath()).fileName();
    if (address.count(u':') == 2)
        g.pdev = address;
    g.id = g.pdev.isEmpty() ? QFileInfo(card).fileName() : g.pdev;
    const QByteArray vendor = slurp(dev + QLatin1String("/vendor"));
    if (amd || vendor == "0x1002") {
        const QString name = QString::fromUtf8(slurp(dev + QLatin1String("/product_name"))).left(48);
        g.name = name.isEmpty() ? QStringLiteral("AMD graphics") : name;
    } else if (vendor == "0x8086") {
        g.name = QStringLiteral("Intel graphics");
    } else if (vendor == "0x10de") {
        g.name = QStringLiteral("NVIDIA graphics (%1)").arg(driver);
    } else {
        g.name = QStringLiteral("Graphics (%1)").arg(driver);
    }
    if (amd) {
        // Only a card with its own number can be asleep here: the small ones nap between frames.
        if (suspended(dev)) {
            g.asleep = true;
            return g;
        }
        const auto busy = number(slurp(amdUse));
        if (!busy)
            return std::nullopt;
        g.busy = round1(qMin(*busy, 100.0));
        g.vramUsed = slurp(dev + QLatin1String("/mem_info_vram_used")).toULongLong();
        g.vramTotal = slurp(dev + QLatin1String("/mem_info_vram_total")).toULongLong();
    } else {
        g.fromClients = true;
    }
    const QDir hw(dev + QLatin1String("/hwmon"));
    for (const QString &h : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if ((g.tempC = readTemp(hw.filePath(h) + QLatin1String("/temp1_input"))))
            break;
    }
    return g;
}

static void byAddress(QList<Gpu> *cards)
{
    std::stable_sort(cards->begin(), cards->end(), [](const Gpu &a, const Gpu &b) { return a.id < b.id; });
}

QList<Gpu> readDrmCards(const QString &sysRoot)
{
    QList<Gpu> cards;
    const QDir drm(sysRoot + QLatin1String("/class/drm"));
    for (const QString &n : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        bool ok = false;
        if (!n.startsWith(QLatin1String("card")) || (n.mid(4).toUInt(&ok), !ok))
            continue;
        if (const auto g = readDrmCard(drm.filePath(n)))
            cards.append(*g);
    }
    byAddress(&cards);
    return cards;
}

void nameApart(QList<Gpu> *cards)
{
    QHash<QString, int> count, seen;
    for (const Gpu &g : *cards)
        ++count[g.name];
    for (Gpu &g : *cards) {
        const QString name = g.name;
        if (count.value(name) > 1)
            g.name = QStringLiteral("%1 %2").arg(name).arg(++seen[name]);
    }
}

// nvidia-smi's answer; nothing when it fails or a wedged driver holds it.
static std::optional<QByteArray> nvidiaSmi(const QStringList &args)
{
    QProcess smi;
    smi.setStandardInputFile(QProcess::nullDevice());
    smi.setStandardErrorFile(QProcess::nullDevice());
    smi.start(QStringLiteral("nvidia-smi"), args);
    if (!smi.waitForFinished(1500)) {
        smi.kill();
        smi.waitForFinished(200);
        return std::nullopt;
    }
    if (smi.exitStatus() != QProcess::NormalExit || smi.exitCode() != 0)
        return std::nullopt;
    return smi.readAllStandardOutput();
}

QList<Gpu> Cards::read()
{
    QList<Gpu> cards = readDrmCards(m_sys);
    m_nvidiaUsed = false;
    const QString driver = m_proc + QLatin1String("/driver/nvidia");
    if (QFile::exists(driver)) {
        const QStringList addresses =
            QDir(driver + QLatin1String("/gpus")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        const bool asleep = !addresses.isEmpty() && std::all_of(addresses.begin(), addresses.end(), [&](const QString &a) {
            return suspended(m_sys + QLatin1String("/bus/pci/devices/") + a);
        });
        if (asleep) {
            for (const QString &a : addresses) {
                Gpu g;
                g.id = g.pdev = a;
                g.name = m_names.value(a, QStringLiteral("NVIDIA graphics"));
                g.asleep = true;
                cards.append(g);
            }
        } else if (const auto csv = nvidiaSmi(
                       {QStringLiteral("--query-gpu=pci.bus_id,name,utilization.gpu,memory.used,memory.total,temperature.gpu"),
                        QStringLiteral("--format=csv,noheader,nounits")})) {
            for (const Gpu &g : parseNvidia(*csv)) {
                m_names.insert(g.id, g.name);
                m_nvidiaUsed = m_nvidiaUsed || g.busy > 0 || g.vramUsed > kIdleVram;
                cards.append(g);
            }
        }
    }
    byAddress(&cards);
    nameApart(&cards);
    return cards;
}

QHash<int, NvidiaUse> Cards::nvidiaApps() const
{
    if (!m_nvidiaUsed)
        return {};
    const auto out = nvidiaSmi({QStringLiteral("pmon"), QStringLiteral("-c"), QStringLiteral("1"),
                                QStringLiteral("-s"), QStringLiteral("um")});
    return out ? parsePmon(*out) : QHash<int, NvidiaUse>();
}

} // namespace uqtasks
