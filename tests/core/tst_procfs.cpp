// /proc parsing, one process read from a fake /proc, the DRM usage stats and ending processes.
#include "endtask.h"
#include "gpuuse.h"
#include "procfs.h"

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
