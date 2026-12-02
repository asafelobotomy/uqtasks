// The Performance view's readings: disks, network adapters, the processor's name and clock,
// pressure, and the rates between two reads of a fixture machine.
#include "perf.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace uqtasks;

static void put(const QString &path, const QByteArray &text)
{
    QDir().mkpath(path.section(u'/', 0, -2));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(text);
}

class TestPerf : public QObject {
    Q_OBJECT
private slots:
    void parsers()
    {
        const auto d = parseDiskstats(" 259 0 nvme0n1 100 0 2000 5 50 0 4000 9 0 700 14\n 7 0 loop0 1 2\n");
        QCOMPARE(d.size(), 1);
        QCOMPARE(d.at(0).name, QStringLiteral("nvme0n1"));
        QCOMPARE(d.at(0).readSectors, quint64(2000));
        QCOMPARE(d.at(0).writeSectors, quint64(4000));
        QCOMPARE(d.at(0).ioMs, quint64(700));

        const auto n = parseNetDev("Inter-|   Receive\n face |bytes\n    lo: 5 1 0 0 0 0 0 0 5 1 0 0 0 0 0 0\n"
                                   "  wlan0: 1000 10 0 0 0 0 0 0 300 3 0 0 0 0 0 0\n");
        QCOMPARE(n.size(), 1);
        QCOMPARE(n.at(0).name, QStringLiteral("wlan0"));
        QCOMPARE(n.at(0).rx, quint64(1000));
        QCOMPARE(n.at(0).tx, quint64(300));

        QCOMPARE(*parsePressure("some avg10=1.50 avg60=0.20 avg300=0.00 total=1\nfull avg10=9.00\n"), 1.5);
        QVERIFY(!parsePressure("full avg10=1.00\n"));
        QCOMPARE(parseCpuModel("processor\t: 0\nmodel name\t: AMD Ryzen 7  5800X 8-Core Processor\n"),
                 QStringLiteral("AMD Ryzen 7 5800X 8-Core Processor"));
        QCOMPARE(parseCpuModel("Processor\t: ARMv7\nHardware\t: BCM2835\n"), QStringLiteral("ARMv7"));
        QVERIFY(showDisk("nvme0n1") && showDisk("sda"));
        QVERIFY(!showDisk("loop3") && !showDisk("zram0") && !showDisk("dm-0") && !showDisk(""));
    }
    void machine()
    {
        QTemporaryDir dir;
        const QString proc = dir.path() + "/proc", sys = dir.path() + "/sys";
        put(proc + "/cpuinfo", "model name\t: Test CPU\n");
        put(proc + "/uptime", "1234.5 99.0\n");
        put(proc + "/pressure/cpu", "some avg10=2.00 avg60=0 avg300=0 total=0\n");
        put(proc + "/diskstats", " 8 0 sda 1 0 1000 0 1 0 1000 0 0 100 0\n 8 1 sda1 1 0 1000 0 1 0 1000 0 0 100 0\n");
        put(proc + "/net/dev", "h\nh\n  eth0: 1000 0 0 0 0 0 0 0 500 0 0 0 0 0 0 0\n  veth1: 9 0 0 0 0 0 0 0 9 0 0 0 0 0 0 0\n");
        put(sys + "/block/sda/size", "2048\n");
        put(sys + "/block/sda/queue/rotational", "1\n");
        put(sys + "/block/sda/device/model", "Spinning Disk\n");
        put(sys + "/class/net/eth0/device/vendor", "0x8086\n");
        put(sys + "/class/net/veth1/operstate", "up\n");
        put(sys + "/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "3000000\n");
        put(sys + "/devices/system/cpu/cpu1/cpufreq/scaling_cur_freq", "1000000\n");

        PerfReader reader(proc, sys);
        Machine m = reader.read(0);
        QCOMPARE(m.cpuModel, QStringLiteral("Test CPU"));
        QCOMPARE(m.uptime, 1234.5);
        QCOMPARE(*m.mhz, 2000.0);
        QCOMPARE(*m.psiCpu, 2.0);
        QVERIFY(!m.psiIo);
        QCOMPARE(m.disks.size(), 1);   // the partition isn't a disk
        QCOMPARE(m.disks.at(0).model, QStringLiteral("Spinning Disk"));
        QCOMPARE(m.disks.at(0).size, quint64(2048) * 512);
        QVERIFY(m.disks.at(0).rotational);
        QCOMPARE(m.disks.at(0).readBps, 0.0);
        QCOMPARE(m.nets.size(), 1);    // only the adapter with hardware behind it
        QCOMPARE(m.nets.at(0).name, QStringLiteral("eth0"));

        put(proc + "/diskstats", " 8 0 sda 1 0 3000 0 1 0 1000 0 0 1100 0\n");
        put(proc + "/net/dev", "h\nh\n  eth0: 3000 0 0 0 0 0 0 0 500 0 0 0 0 0 0 0\n");
        m = reader.read(2.0);
        QCOMPARE(m.disks.at(0).readBps, 2000.0 * 512 / 2);
        QCOMPARE(m.disks.at(0).writeBps, 0.0);
        QCOMPARE(m.disks.at(0).busy, 50.0);   // 1000 ms of I/O in 2 s
        QCOMPARE(m.nets.at(0).rxBps, 1000.0);
        QCOMPARE(m.nets.at(0).rxTotal, quint64(3000));
    }
};

QTEST_GUILESS_MAIN(TestPerf)
#include "tst_perf.moc"
