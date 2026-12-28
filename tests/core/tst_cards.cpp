// The graphics cards: nvidia-smi's two answers, sysfs, and a laptop with two cards read the whole
// way (its files and nvidia-smi's idle answer are copied from a real UHD 630 + GTX 1060 laptop).
#include "cards.h"
#include "sampler.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace uqtasks;

static constexpr quint64 MiB = 1024 * 1024;

static void put(const QString &path, const QByteArray &text)
{
    QDir().mkpath(path.section(u'/', 0, -2));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}

/// A PCI card at `address` with `driver`, as /sys/class/drm/`name` shows it.
static void card(const QString &sys, const QString &name, const QString &address, const QByteArray &vendor, const QString &driver)
{
    const QString pci = sys + "/devices/pci0000:00/" + address;
    put(pci + "/vendor", vendor + "\n");
    put(pci + "/power/runtime_status", "active\n");
    put(sys + "/bus/pci/drivers/" + driver + "/bind", "");
    QVERIFY(QDir().mkpath(sys + "/class/drm/" + name));
    QVERIFY(QDir().mkpath(sys + "/bus/pci/devices"));
    QVERIFY(QFile::link(pci, sys + "/class/drm/" + name + "/device"));
    QVERIFY(QFile::link(pci, sys + "/bus/pci/devices/" + address));
    QVERIFY(QFile::link(sys + "/bus/pci/drivers/" + driver, pci + "/driver"));
}

/// An nvidia-smi that answers from `dir`/query and `dir`/pmon and notes each call in `dir`/calls.
static void fakeSmi(const QString &dir)
{
    const QString smi = dir + "/bin/nvidia-smi";
    put(smi, "#!/bin/sh\nd=" + dir.toUtf8() + "\necho \"$1\" >> $d/calls\n"
             "case \"$1\" in pmon) cat $d/pmon ;; *) cat $d/query ;; esac\n");
    QVERIFY(QFile::setPermissions(smi, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    qputenv("PATH", (dir + "/bin:").toUtf8() + qgetenv("PATH"));
}

static QByteArray calls(const QString &dir)
{
    QFile f(dir + "/calls");
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

class TestCards : public QObject {
    Q_OBJECT
    QByteArray m_path = qgetenv("PATH");
private slots:
    void cleanup() { qputenv("PATH", m_path); }

    void nvidiaQuery()
    {
        const auto g = parseNvidia("00000000:01:00.0, NVIDIA GeForce GTX 1060, 0, 3, 6144, 37\n"
                                   "00000000:0A:00.0, NVIDIA T400, 87, 2048, 24576, [N/A]\nbad line\n");
        QCOMPARE(g.size(), 2);
        QCOMPARE(g.at(0).id, QStringLiteral("0000:01:00.0"));   // as the kernel writes it
        QCOMPARE(g.at(0).name, QStringLiteral("NVIDIA GeForce GTX 1060"));
        QCOMPARE(g.at(0).vramTotal, 6144 * MiB);
        QCOMPARE(*g.at(0).tempC, 37.0);
        QCOMPARE(g.at(1).id, QStringLiteral("0000:0a:00.0"));
        QCOMPARE(g.at(1).busy, 87.0);
        QVERIFY(!g.at(1).tempC);
        QVERIFY(parseNvidia("00000000:01:00.0, Card, [N/A], 1, 2, 3\n").isEmpty());
    }
    void nvidiaApps()
    {
        const auto apps = parsePmon(
            "# gpu         pid   type     sm    mem    enc    dec    jpg    ofa     fb   ccpm    command \n"
            "# Idx           #    C/G      %      %      %      %      %      %     MB     MB    name \n"
            "    0       4242     G     61     20      -      -      -      -    900      0    game.exe\n"
            "    0       4300     C      -      -      5     72      -      -    128      0    some player\n"
            "    1       4242     G     12      1      -      -      -      -    100      0    game.exe\n");
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps.value(4242).busy, 61.0);
        QCOMPARE(apps.value(4242).vram, 1000 * MiB);   // on both cards
        QCOMPARE(apps.value(4300).busy, 72.0);         // the video decoder is its busiest
        // Nothing on the card, and an older driver's columns.
        QVERIFY(parsePmon("# gpu         pid   type     sm    mem    enc    dec    jpg    ofa    command \n"
                          "# Idx           #    C/G      %      %      %      %      %      %    name \n"
                          "    0          -     -      -      -      -      -      -      -    -              \n").isEmpty());
        const auto old = parsePmon("# gpu        pid  type    sm   mem   enc   dec   command\n"
                                   "# Idx          #   C/G     %     %     %     %   name\n"
                                   "    0       77     G    30    10     0     0   x\n");
        QCOMPARE(old.value(77).busy, 30.0);
        QVERIFY(parsePmon("No devices were found\n").isEmpty());
    }
    void amd()
    {
        QTemporaryDir dir;
        const QString sys = dir.path();
        card(sys, "card1", "0000:03:00.0", "0x1002", "amdgpu");
        const QString dev = sys + "/class/drm/card1/device/";
        put(dev + "gpu_busy_percent", "37\n");
        put(dev + "mem_info_vram_used", "1048576\n");
        put(dev + "mem_info_vram_total", "8589934592\n");
        put(dev + "hwmon/hwmon3/temp1_input", "61000\n");
        put(sys + "/class/drm/card1-DP-1/status", "connected\n");
        auto g = readDrmCards(sys);
        QCOMPARE(g.size(), 1);
        QCOMPARE(g.first().name, QStringLiteral("AMD graphics"));
        QCOMPARE(g.first().busy, 37.0);
        QCOMPARE(g.first().vramTotal, quint64(8589934592));
        QCOMPARE(*g.first().tempC, 61.0);
        QVERIFY(!g.first().fromClients);

        // A second one, powered off: listed, and not read.
        card(sys, "card0", "0000:0b:00.0", "0x1002", "amdgpu");
        put(sys + "/class/drm/card0/device/gpu_busy_percent", "99\n");
        put(sys + "/class/drm/card0/device/power/runtime_status", "suspended\n");
        g = readDrmCards(sys);
        nameApart(&g);
        QCOMPARE(g.size(), 2);
        QCOMPARE(g.at(0).name, QStringLiteral("AMD graphics 1"));
        QCOMPARE(g.at(1).name, QStringLiteral("AMD graphics 2"));
        QVERIFY(g.at(1).asleep);
        QCOMPARE(g.at(1).busy, 0.0);
        QVERIFY(readDrmCards(sys + "/none").isEmpty());
    }
    void hybrid()
    {
        QTemporaryDir dir;
        const QString proc = dir.path() + "/proc", sys = dir.path() + "/sys";
        put(proc + "/stat", "cpu  1 1 1 1 1 0 0 0\ncpu0 1 1 1 1 1 0 0 0\n");
        QVERIFY(QDir().mkpath(proc + "/driver/nvidia/gpus/0000:01:00.0"));
        card(sys, "card0", "0000:01:00.0", "0x10de", "nvidia");
        card(sys, "card1", "0000:00:02.0", "0x8086", "i915");
        // The desktop, drawing on the Intel card, and a game on the NVIDIA one.
        const auto process = [&](const QString &pid, const QByteArray &name) {
            const QString p = proc + u'/' + pid;
            put(p + "/stat", pid.toUtf8() + " (" + name + ") S 1 1 1 0 -1 0 10 0 0 0 250 50 0 0 20 0 3 0 98765 1000 100 1");
            put(p + "/statm", "5000 1200 300 1 0 900 0\n");
            put(p + "/status", "Name:\t" + name + "\nUid:\t1000\t1000\t1000\t1000\n");
            put(p + "/cmdline", name + '\0');
            QVERIFY(QDir().mkpath(p + "/fd"));
        };
        process("1280", "Hyprland");
        process("4242", "game");
        QVERIFY(QFile::link("/dev/dri/renderD128", proc + "/1280/fd/51"));
        QVERIFY(QFile::link("/dev/dri/renderD129", proc + "/1280/fd/22"));
        QVERIFY(QFile::link("/dev/dri/renderD129", proc + "/4242/fd/9"));
        const QByteArray i915 = "drm-driver:\ti915\ndrm-client-id:\t37\ndrm-pdev:\t0000:00:02.0\n"
                                "drm-total-system0:\t219548 KiB\ndrm-resident-system0:\t2048 KiB\n"
                                "drm-resident-stolen-system0:\t0\ndrm-engine-render:\t%1 ns\ndrm-engine-copy:\t0 ns\n";
        put(proc + "/1280/fdinfo/51", QByteArray(i915).replace("%1", "1000"));
        put(proc + "/1280/fdinfo/22", "pos:\t0\nflags:\t02100002\n");   // NVIDIA's driver says nothing here
        put(proc + "/4242/fdinfo/9", "pos:\t0\nflags:\t02100002\n");
        fakeSmi(dir.path());
        put(dir.path() + "/query", "00000000:01:00.0, NVIDIA GeForce GTX 1060, 0, 3, 6144, 37\n");
        put(dir.path() + "/pmon", "# gpu pid type sm mem enc dec jpg ofa fb ccpm command\n"
                                  "# Idx # C/G % % % % % % MB MB name\n0 4242 G 61 20 - - - - 900 0 game\n");

        Sampler s(proc, sys);
        s.me = 1000;
        s.setAppDirs({dir.path() + "/none"});
        Snapshot snap = s.sample({});
        QCOMPARE(snap.gpus.size(), 2);
        QCOMPARE(snap.gpus.at(0).name, QStringLiteral("Intel graphics"));   // the built-in one first
        QCOMPARE(snap.gpus.at(1).name, QStringLiteral("NVIDIA GeForce GTX 1060"));
        QCOMPARE(calls(dir.path()), QByteArray("--query-gpu=pci.bus_id,name,utilization.gpu,memory.used,memory.total,temperature.gpu\n"));

        // Both at work: each card has its own number, and each program the one it uses.
        put(proc + "/1280/fdinfo/51", QByteArray(i915).replace("%1", "3600000000000"));
        put(dir.path() + "/query", "00000000:01:00.0, NVIDIA GeForce GTX 1060, 64, 950, 6144, 70\n");
        QTest::qWait(20);
        snap = s.sample({});
        QCOMPARE(snap.gpus.at(0).busy, 100.0);
        QCOMPARE(snap.gpus.at(1).busy, 64.0);
        QCOMPARE(snap.rows.size(), 2);
        for (const Row &r : snap.rows) {
            QCOMPARE(r.gpu, r.proc.pid == 1280 ? 100.0 : 61.0);
            QCOMPARE(r.vram, r.proc.pid == 1280 ? 2 * MiB : 900 * MiB);
        }

        // Asleep: the card is named from before, and nvidia-smi, which would wake it, isn't run.
        put(sys + "/bus/pci/devices/0000:01:00.0/power/runtime_status", "suspended\n");
        const QByteArray before = calls(dir.path());
        snap = s.sample({});
        QCOMPARE(snap.gpus.size(), 2);
        QVERIFY(snap.gpus.at(1).asleep);
        QCOMPARE(snap.gpus.at(1).name, QStringLiteral("NVIDIA GeForce GTX 1060"));
        QCOMPARE(calls(dir.path()), before);

        // Per-program readings off: only the card that keeps its own number is left.
        put(sys + "/bus/pci/devices/0000:01:00.0/power/runtime_status", "active\n");
        s.readGpu = false;
        snap = s.sample({});
        QCOMPARE(snap.gpus.size(), 1);
        QCOMPARE(snap.gpus.first().busy, 64.0);
        QCOMPARE(calls(dir.path()).count("pmon"), 1);
    }
};

QTEST_GUILESS_MAIN(TestCards)
#include "tst_cards.moc"
