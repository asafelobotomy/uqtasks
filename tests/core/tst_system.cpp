// The machine's readings: /proc/stat, /proc/meminfo, nvidia-smi's CSV, AMD's sysfs and hwmon.
#include "system.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace uqtasks;

static void put(const QString &path, const QByteArray &text)
{
    QDir().mkpath(path.section(u'/', 0, -2));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}

class TestSystem : public QObject {
    Q_OBJECT
private slots:
    void cpuStat()
    {
        const auto a = parseCpuStat("cpu  100 0 100 700 100 0 0 0 0 0\ncpu0 50 0 50 350 50 0 0 0\n"
                                    "cpu1 50 0 50 350 50 0 0 0\nintr 1 2 3\n");
        QVERIFY(a);
        QCOMPARE(a->all.total, quint64(1000));
        QCOMPARE(a->all.busy, quint64(200));
        QCOMPARE(a->cores.size(), 2);
        const auto b = parseCpuStat("cpu  400 0 100 900 100 0 0 0\n");
        QCOMPARE(busyPercent(a->all, b->all), 60.0);
        QCOMPARE(busyPercent(b->all, a->all), 0.0);
        QVERIFY(!parseCpuStat("cpu0 1 2 3 4\n"));
    }
    void meminfo()
    {
        const auto m = parseMeminfo("MemTotal:       16000000 kB\nMemFree: 1 kB\nMemAvailable:    8000000 kB\n"
                                    "SwapTotal:       2000 kB\nSwapFree:        500 kB\n");
        QVERIFY(m);
        QCOMPARE(m->total, quint64(16000000) * 1024);
        QCOMPARE(m->available, quint64(8000000) * 1024);
        QCOMPARE(m->swapTotal - m->swapFree, quint64(1500) * 1024);
        QVERIFY(!parseMeminfo("MemTotal: 5 kB\n"));
    }
    void nvidia()
    {
        const auto g = parseNvidia("NVIDIA GeForce RTX 3060, 12, 1024, 12288, 51\n"
                                   "NVIDIA GeForce RTX 4090, 87, 2048, 24576, [N/A]\nbad line\n");
        QVERIFY(g);
        QCOMPARE(g->name, QStringLiteral("NVIDIA GeForce RTX 4090"));
        QCOMPARE(g->busy, 87.0);
        QCOMPARE(g->vramUsed, quint64(2048) * 1024 * 1024);
        QVERIFY(!g->tempC);
        QVERIFY(!parseNvidia("Card, [N/A], 1, 2, 3\n"));
    }
    void sysfs()
    {
        QTemporaryDir dir;
        const QString card = dir.path() + "/class/drm/card1/device/";
        put(card + "gpu_busy_percent", "37\n");
        put(card + "mem_info_vram_used", "1048576\n");
        put(card + "mem_info_vram_total", "8589934592\n");
        put(card + "hwmon/hwmon3/temp1_input", "61000\n");
        put(dir.path() + "/class/drm/card1-DP-1/status", "connected\n");
        const auto g = readAmd(dir.path());
        QVERIFY(g);
        QCOMPARE(g->name, QStringLiteral("AMD graphics"));
        QCOMPARE(g->busy, 37.0);
        QCOMPARE(g->vramTotal, quint64(8589934592));
        QCOMPARE(*g->tempC, 61.0);

        put(dir.path() + "/class/hwmon/hwmon0/name", "acpitz\n");
        put(dir.path() + "/class/hwmon/hwmon0/temp1_input", "40000\n");
        put(dir.path() + "/class/hwmon/hwmon1/name", "k10temp\n");
        put(dir.path() + "/class/hwmon/hwmon1/temp3_input", "55500\n");
        put(dir.path() + "/class/hwmon/hwmon1/temp1_input", "52250\n");
        put(dir.path() + "/class/hwmon/hwmon2/name", "nvme\n");
        put(dir.path() + "/class/hwmon/hwmon2/temp1_input", "30000\n");
        const QString sensor = findSensor(dir.path());
        QVERIFY(sensor.endsWith("hwmon1/temp1_input"));
        QCOMPARE(*readTemp(sensor), 52.3);
        QVERIFY(!readAmd(dir.path() + "/none"));
    }
    void otherCards()
    {
        // An Intel card: a name and an address, no busy number of its own.
        QTemporaryDir dir;
        const QString pci = dir.path() + "/devices/pci0000:00/0000:00:02.0";
        put(pci + "/vendor", "0x8086\n");
        put(dir.path() + "/bus/pci/drivers/i915/bind", "");
        QVERIFY(QDir().mkpath(dir.path() + "/class/drm/card0"));
        QVERIFY(QFile::link(pci, dir.path() + "/class/drm/card0/device"));
        QVERIFY(QFile::link(dir.path() + "/bus/pci/drivers/i915", pci + "/driver"));
        QVERIFY(!readAmd(dir.path()));
        const auto g = readDrmCard(dir.path());
        QVERIFY(g);
        QVERIFY(g->fromClients);
        QCOMPARE(g->name, QStringLiteral("Intel graphics"));
        QCOMPARE(g->pdev, QStringLiteral("0000:00:02.0"));
        QVERIFY(!g->tempC);
        System sys(dir.path() + "/proc", dir.path());
        QVERIFY(sys.gpu() && sys.gpu()->fromClients);

        // NVIDIA's own driver and plain screens are left out.
        QTemporaryDir nv;
        const QString dev = nv.path() + "/devices/0000:01:00.0";
        put(dev + "/vendor", "0x10de\n");
        put(nv.path() + "/drivers/nvidia/bind", "");
        QVERIFY(QDir().mkpath(nv.path() + "/class/drm/card1"));
        QVERIFY(QFile::link(dev, nv.path() + "/class/drm/card1/device"));
        QVERIFY(QFile::link(nv.path() + "/drivers/nvidia", dev + "/driver"));
        QVERIFY(!readDrmCard(nv.path()));
    }
    void wholeMachine()
    {
        QTemporaryDir dir;
        put(dir.path() + "/proc/stat", "cpu  1 1 1 1 1 0 0 0\ncpu0 1 1 1 1 1 0 0 0\n");
        put(dir.path() + "/proc/meminfo", "MemTotal: 100 kB\nMemAvailable: 40 kB\n");
        System sys(dir.path() + "/proc", dir.path() + "/sys");
        QVERIFY(sys.cpu());
        QCOMPARE(sys.memory()->available, quint64(40 * 1024));
        QVERIFY(!sys.temperature());
        QVERIFY(!sys.gpu());
        QVERIFY(System::hz() > 0);
        QVERIFY(System::pageSize() >= 4096);
    }
};

QTEST_GUILESS_MAIN(TestSystem)
#include "tst_system.moc"
