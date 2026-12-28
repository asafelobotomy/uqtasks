// /proc parsing, one process read from a fake /proc, the DRM usage stats and ending processes.
#include "endtask.h"
#include "gpuuse.h"
#include "procfs.h"
#include "sampler.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <unistd.h>

using namespace uqtasks;

static void put(const QString &path, const QByteArray &text)
{
    QDir().mkpath(path.section(u'/', 0, -2));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}

class TestProcfs : public QObject {
    Q_OBJECT
private slots:
    void stat()
    {
        const auto s = parseStat("1234 (Web Content (x)) S 1000 1234 1234 0 -1 4194560 10 0 0 0 "
                                 "250 50 0 0 20 -5 31 0 98765 1000 100 18446744073709551615");
        QVERIFY(s);
        QCOMPARE(s->comm, QStringLiteral("Web Content (x)"));
        QCOMPARE(s->state, 'S');
        QCOMPARE(s->ppid, 1000);
        QCOMPARE(s->ticks, quint64(300));
        QCOMPARE(s->nice, -5);
        QCOMPARE(s->threads, 31);
        QCOMPARE(s->start, quint64(98765));
        QVERIFY(!parseStat("12 (short) S 1"));
        QVERIFY(!parseStat("garbage"));
    }
    void smallParsers()
    {
        QCOMPARE(parseRss("5000 1200 300 1 0 900 0\n", 4096), quint64(1200 * 4096));
        QCOMPARE(parseRss("", 4096), quint64(0));
        QCOMPARE(parseUid("Name:\tx\nUid:\t1000\t1000\t1000\t1000\n"), qint64(1000));
        QCOMPARE(parseUid("Name:\tx\n"), qint64(-1));
        QCOMPARE(parseCmdline(QByteArray("/usr/bin/foo\0--bar\0\0", 18)), QStringList({"/usr/bin/foo", "--bar"}));
        QCOMPARE(parseUnit("0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-uq-firefox-1a2b3c4d.scope\n"),
                 QStringLiteral("app-uq-firefox-1a2b3c4d.scope"));
        QCOMPARE(parseUnit("0::/user.slice/user-1000.slice/user@1000.service/session.slice/pipewire.service\n"),
                 QStringLiteral("pipewire.service"));
        QCOMPARE(parseUnit("0::/init.scope\n"), QStringLiteral("init.scope"));
        QCOMPARE(parseUnit("0::/\n"), QString());
    }
    void appUnits_data()
    {
        QTest::addColumn<QString>("unit");
        QTest::addColumn<QString>("app");
        QTest::newRow("uQ") << "app-uq-org_mozilla_firefox-1a2b3c4d.scope" << "org_mozilla_firefox";
        QTest::newRow("uQ dash in id") << "app-uq-code-oss-0000beef.scope" << "code-oss";
        QTest::newRow("gnome") << "app-gnome-org.gnome.Nautilus-4242.scope" << "org_gnome_nautilus";
        QTest::newRow("service") << "app-firefox@1a2b.service" << "firefox";
        QTest::newRow("launcher service") << "app-flatpak-com.spotify.Client@99.service" << "com_spotify_client";
        QTest::newRow("escaped dash") << "app-org.kde.foo\\x2dbar@1.service" << "org_kde_foo-bar";
        QTest::newRow("uQ telegram") << "app-uq-org_telegram_desktop-00000001.scope" << "org_telegram_desktop";
        QTest::newRow("telegram service") << "app-org.telegram.desktop@1.service" << "org_telegram_desktop";
        QTest::newRow("not an app") << "pipewire.service" << "";
        QTest::newRow("session") << "session-2.scope" << "";
    }
    void appUnits()
    {
        QFETCH(QString, unit);
        QFETCH(QString, app);
        QCOMPARE(appFromUnit(unit), app);
    }
    void keysAndNames()
    {
        QCOMPARE(appKey("org.mozilla.firefox.desktop"), QStringLiteral("org_mozilla_firefox"));
        QCOMPARE(appKey("Code"), QStringLiteral("code"));
        QCOMPARE(stemKey("org.telegram.desktop"), QStringLiteral("org_telegram_desktop"));
        QCOMPARE(programName("/usr/lib/firefox/firefox (deleted)", {}, "x"), QStringLiteral("firefox"));
        QCOMPARE(programName("", {"/opt/app/run --x"}, "x"), QStringLiteral("run"));
        QCOMPARE(programName("", {}, "kworker"), QStringLiteral("kworker"));
    }
    void readFromFakeProc()
    {
        QTemporaryDir dir;
        const QString p = dir.path() + "/4242";
        put(p + "/stat", "4242 (bash) R 1 4242 4242 0 -1 0 0 0 0 0 7 3 0 0 20 0 1 0 555 0 0");
        put(p + "/statm", "100 10 5 0 0 0 0");
        put(p + "/status", "Name:\tbash\nUid:\t1000\t1000\t1000\t1000\n");
        put(p + "/cmdline", QByteArray("/usr/bin/bash\0-l\0", 17));
        put(p + "/cgroup", "0::/user.slice/app.slice/app-uq-kitty-00000001.scope\n");
        QVERIFY(QFile::link("/usr/bin/bash", p + "/exe"));
        put(dir.path() + "/99/stat", "99 (kthreadd) S 2 0 0 0 -1 0 0 0 0 0 0 0 0 0 20 0 1 0 1 0 0");
        put(dir.path() + "/self/stat", "x");

        QList<int> pids = listPids(dir.path());
        std::sort(pids.begin(), pids.end());
        QCOMPARE(pids, QList<int>({99, 4242}));
        const auto proc = readProcess(dir.path(), 4242, 4096);
        QVERIFY(proc);
        QCOMPARE(proc->name, QStringLiteral("bash"));
        QCOMPARE(proc->uid, qint64(1000));
        QCOMPARE(proc->rss, quint64(10 * 4096));
        QCOMPARE(proc->ticks, quint64(10));
        QCOMPARE(proc->app, QStringLiteral("kitty"));
        QVERIFY(!readProcess(dir.path(), 99, 4096));       // a kernel thread
        QVERIFY(readProcess(dir.path(), 99, 4096, true));
        QVERIFY(!readProcess(dir.path(), 7, 4096));        // gone
    }
    void drmCardFromClients()
    {
        // Intel's i915: time per engine, memory as RAM held for the card, the card's address.
        const DrmClient a = parseFdinfo("drm-driver:\ti915\ndrm-pdev:\t0000:00:02.0\ndrm-client-id:\t7\n"
                                        "drm-engine-render:\t1000000 ns\ndrm-engine-video:\t0 ns\n"
                                        "drm-total-system0:\t64 MiB\ndrm-resident-system0:\t32 MiB\n");
        QVERIFY(a.valid);
        QCOMPARE(a.pdev, QStringLiteral("0000:00:02.0"));
        QCOMPARE(a.vram, quint64(32) * 1024 * 1024);
        // A separate Intel card's own memory wins over the RAM it also holds.
        QCOMPARE(parseFdinfo("drm-driver:\txe\ndrm-client-id:\t1\ndrm-resident-system:\t9 MiB\n"
                             "drm-resident-local0:\t2 MiB\n").vram, quint64(2) * 1024 * 1024);

        DrmClient a2 = a, b = a, b2 = a, other = a;
        a2.engineNs["render"] = 3000000;                 // +2 ms
        b.clientId = 8;
        b2.clientId = 8;
        b2.engineNs["render"] = 2000000;                 // +1 ms
        b2.engineNs["video"] = 1500000;                  // +1.5 ms on another engine
        other.clientId = 9;
        other.pdev = QStringLiteral("0000:03:00.0");     // another card
        DrmClient other2 = other;
        other2.engineNs["render"] = 9000000;
        const QHash<quint64, DrmClient> before{{7, a}, {8, b}, {9, other}};
        const QHash<quint64, DrmClient> now{{7, a2}, {8, b2}, {9, other2}, {10, a}};   // 10 is new: no gain yet
        const CardUse use = cardBusy(before, now, 10000000, QStringLiteral("0000:00:02.0"));
        QVERIFY(use.any);
        QCOMPARE(use.busy, 30.0);                        // render: 2 + 1 of 10 ms
        QCOMPARE(use.vram, quint64(3) * 32 * 1024 * 1024);
        QCOMPARE(cardBusy(before, now, 10000000, QString()).busy, 100.0);   // any card: 2 + 1 + 8, capped
        QCOMPARE(cardBusy(before, now, 0, QString()).busy, 0.0);
        QVERIFY(!cardBusy({}, {}, 1000, QString()).any);

        // xe counts cycles against the engine class's own clock.
        const DrmClient x = parseFdinfo("drm-driver:\txe\ndrm-client-id:\t3\ndrm-cycles-rcs:\t100\n"
                                        "drm-total-cycles-rcs:\t1000\ndrm-engine-capacity-rcs:\t1\n");
        QCOMPARE(x.cycles.value("rcs"), quint64(100));
        DrmClient x2 = x;
        x2.cycles["rcs"] = 350;
        x2.totalCycles["rcs"] = 2000;
        QCOMPARE(cardBusy({{3, x}}, {{3, x2}}, 5, QString()).busy, 25.0);
        GpuUse was, is;
        was.any = is.any = true;
        was.cycles = x.cycles;
        was.totalCycles = x.totalCycles;
        is.cycles = x2.cycles;
        is.totalCycles = x2.totalCycles;
        QCOMPARE(gpuPercent(was, is, 5), 25.0);
    }
    void sampledCard()
    {
        // The whole way: a fake machine with an Intel card and one program drawing on it.
        QTemporaryDir dir;
        const QString proc = dir.path() + "/proc", sys = dir.path() + "/sys";
        put(proc + "/stat", "cpu  1 1 1 1 1 0 0 0\ncpu0 1 1 1 1 1 0 0 0\n");
        put(proc + "/meminfo", "MemTotal: 100 kB\nMemAvailable: 40 kB\n");
        const QString p = proc + "/4242";
        put(p + "/stat", "4242 (game) S 1 4242 4242 0 -1 4194560 10 0 0 0 250 50 0 0 20 0 3 0 98765 1000 100 1");
        put(p + "/statm", "5000 1200 300 1 0 900 0\n");
        put(p + "/status", "Name:\tgame\nUid:\t1000\t1000\t1000\t1000\n");
        put(p + "/cmdline", QByteArray("/usr/bin/game\0", 14));
        put(p + "/cgroup", "0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-game.scope\n");
        QVERIFY(QDir().mkpath(p + "/fd"));
        QVERIFY(QFile::link("/dev/dri/renderD128", p + "/fd/5"));
        const QByteArray info = "drm-driver:\ti915\ndrm-pdev:\t0000:00:02.0\ndrm-client-id:\t7\n"
                                "drm-resident-system0:\t32 MiB\ndrm-engine-render:\t%1 ns\n";
        put(p + "/fdinfo/5", QByteArray(info).replace("%1", "1000"));
        const QString pci = sys + "/devices/pci0000:00/0000:00:02.0";
        put(pci + "/vendor", "0x8086\n");
        put(sys + "/bus/pci/drivers/i915/bind", "");
        QVERIFY(QDir().mkpath(sys + "/class/drm/card0"));
        QVERIFY(QFile::link(pci, sys + "/class/drm/card0/device"));
        QVERIFY(QFile::link(sys + "/bus/pci/drivers/i915", pci + "/driver"));

        Sampler s(proc, sys);
        s.me = 1000;
        s.setAppDirs({dir.path() + "/none"});
        Snapshot first = s.sample({});
        QCOMPARE(first.gpus.size(), 1);
        QCOMPARE(first.gpus.first().name, QStringLiteral("Intel graphics"));
        QCOMPARE(first.gpus.first().busy, 0.0);
        QCOMPARE(first.gpus.first().vramUsed, quint64(32) * 1024 * 1024);
        // The engine ran for as long as an hour: far more than the time between two looks.
        put(p + "/fdinfo/5", QByteArray(info).replace("%1", "3600000000000"));
        QTest::qWait(20);
        const Snapshot second = s.sample({});
        QCOMPARE(second.gpus.size(), 1);
        QCOMPARE(second.gpus.first().busy, 100.0);
        QCOMPARE(second.rows.size(), 1);
        QCOMPARE(second.rows.first().gpu, 100.0);
        // With per-program readings off there is nothing true to show for such a card.
        s.readGpu = false;
        QVERIFY(s.sample({}).gpus.isEmpty());
    }
    void drmFdinfo()
    {
        const DrmClient c = parseFdinfo("pos:\t0\nflags:\t02100002\ndrm-driver:\tamdgpu\n"
                                        "drm-client-id:\t42\ndrm-engine-gfx:\t1000000 ns\n"
                                        "drm-engine-compute:\t500 ns\ndrm-engine-capacity-gfx:\t2\n"
                                        "drm-memory-vram:\t2048 KiB\ndrm-resident-vram:\t4 MiB\n");
        QVERIFY(c.valid);
        QCOMPARE(c.clientId, quint64(42));
        QCOMPARE(c.engineNs.value("gfx"), quint64(1000000));
        QCOMPARE(c.engineNs.size(), 2);
        QCOMPARE(c.vram, quint64(4 * 1024 * 1024));
        QVERIFY(!parseFdinfo("pos:\t0\nflags:\t0\n").valid);

        GpuUse a, b;
        a.any = b.any = true;
        a.engineNs = {{"gfx", 1000}, {"compute", 0}};
        b.engineNs = {{"gfx", 501000}, {"compute", 100000}};
        QCOMPARE(gpuPercent(a, b, 1000000), 50.0);
        QCOMPARE(gpuPercent(a, b, 0), 0.0);
        QCOMPARE(gpuPercent(GpuUse(), b, 1000000), 0.0);
    }
    void ending()
    {
        QCOMPARE(signalProcess(1, false), Sent::Refused);
        QCOMPARE(signalProcess(getpid(), true), Sent::Refused);
        QCOMPARE(signalProcess(0x3ffffff0, false), Sent::Gone);
        QCOMPARE(pkexecArgs({1, 300, 301}, true),
                 QStringList({"/usr/bin/kill", "-s", "KILL", "--", "300", "301"}));
        QVERIFY(riskOf("Hyprland").contains("session"));
        QVERIFY(riskOf("pipewire").contains("Sound"));
        QCOMPARE(riskOf("firefox"), QString());
    }
};

QTEST_GUILESS_MAIN(TestProcfs)
#include "tst_procfs.moc"
