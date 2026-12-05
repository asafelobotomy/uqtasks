// Finding apps: desktop entries, Hyprland's clients, and grouping processes into apps.
#include "apps.h"

#include <QTemporaryDir>
#include <QTest>

using namespace uqtasks;

static Process proc(int pid, int ppid, qint64 uid, const QString &name, const QString &unit = {})
{
    Process p;
    p.pid = pid;
    p.ppid = ppid;
    p.uid = uid;
    p.name = name;
    p.comm = name;
    p.unit = unit;
    p.app = appFromUnit(unit);
    return p;
}

class TestApps : public QObject {
    Q_OBJECT
private slots:
    void desktopIndex()
    {
        DesktopIndex idx;
        idx.add("org.mozilla.firefox", "[Desktop Entry]\nType=Application\nName=Firefox\nIcon=firefox\n"
                                       "Exec=/usr/lib/firefox/firefox %u\nStartupWMClass=firefox\n"
                                       "[Desktop Action new]\nName=New Window\n");
        idx.add("code", "[Desktop Entry]\nName=Visual Studio Code\nIcon=vscode\nExec=env FOO=1 code --x %F\n");
        idx.add("link", "[Desktop Entry]\nType=Link\nName=A link\n");
        idx.add("org.mozilla.firefox", "[Desktop Entry]\nName=Shadowed\n");
        QCOMPARE(idx.size(), 2);
        QCOMPARE(idx.find("org_mozilla_firefox")->name, QStringLiteral("Firefox"));
        QCOMPARE(idx.find("firefox")->icon, QStringLiteral("firefox"));
        QCOMPARE(idx.find("Code")->name, QStringLiteral("Visual Studio Code"));
        QVERIFY(!idx.find("nothing"));
        // Telegram's id ends in .desktop: its unit, its id and its file name all find it.
        idx.add("org.telegram.desktop", "[Desktop Entry]\nName=Telegram\nExec=Telegram -- %u\n");
        QCOMPARE(idx.find("org_telegram_desktop")->name, QStringLiteral("Telegram"));
        QCOMPARE(idx.find("org.telegram.desktop")->name, QStringLiteral("Telegram"));
        QCOMPARE(idx.find("org.telegram.desktop.desktop")->name, QStringLiteral("Telegram"));
        QVERIFY(!idx.find(""));

        QTemporaryDir dir;
        QDir().mkpath(dir.path() + "/a/applications");
        QFile f(dir.path() + "/a/applications/org.kde.dolphin.desktop");
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Desktop Entry]\nName=Dolphin\nIcon=system-file-manager\nExec=dolphin %u\n");
        f.close();
        DesktopIndex disk;
        disk.load({dir.path() + "/a", dir.path() + "/missing"});
        QCOMPARE(disk.find("dolphin")->id, QStringLiteral("org.kde.dolphin"));
    }
    void clients()
    {
        const auto w = parseClients(R"([{"pid": 10, "class": "firefox", "title": "Hello"},
                                        {"pid": 0, "class": "x"}, {"pid": 11, "class": "", "initialClass": "kitty"}])");
        QCOMPARE(w.size(), 2);
        QCOMPARE(w.at(1).cls, QStringLiteral("kitty"));
        QVERIFY(parseClients("not json").isEmpty());
    }
    void grouping()
    {
        DesktopIndex idx;
        idx.add("org.mozilla.firefox", "[Desktop Entry]\nName=Firefox\nIcon=firefox\nStartupWMClass=firefox\n");
        idx.add("kitty", "[Desktop Entry]\nName=kitty\nIcon=kitty\n");
        const QList<Process> procs = {
            proc(1, 0, 0, "systemd"),
            proc(500, 1, 0, "NetworkManager", "NetworkManager.service"),
            proc(900, 1, 1000, "pipewire", "pipewire.service"),
            proc(901, 1, 1000, "pipewire-pulse", "pipewire.service"),
            proc(1000, 1, 1000, "firefox", "app-uq-org_mozilla_firefox-00000001.scope"),
            proc(1001, 1000, 1000, "firefox", "app-uq-org_mozilla_firefox-00000001.scope"),
            proc(1100, 1, 1000, "kitty"),
            proc(1101, 1100, 1000, "zsh"),
            proc(1102, 1101, 1000, "make"),
            proc(1200, 1, 1000, "Spotify"),
            proc(1300, 1, 1000, "sleep"),
        };
        const QList<Window> windows = {{1000, "firefox", "Mozilla Firefox"}, {1100, "kitty", "~"},
                                       {1100, "kitty", "~/src"}, {1200, "Spotify", "Spotify Premium"}};
        const QList<Group> g = groupProcesses(procs, windows, 1000, idx);
        auto find = [&](const QString &key) -> const Group * {
            for (const Group &x : g)
                if (x.key == key)
                    return &x;
            return nullptr;
        };
        const Group *ff = find("app:org_mozilla_firefox");
        QVERIFY(ff);
        QCOMPARE(ff->name, QStringLiteral("Firefox"));
        QCOMPARE(ff->pids, QList<int>({1000, 1001}));
        QCOMPARE(ff->titles, QStringList({"Mozilla Firefox"}));
        const Group *kitty = find("app:kitty");
        QVERIFY(kitty);
        QCOMPARE(kitty->pids, QList<int>({1100, 1101, 1102}));
        QCOMPARE(kitty->titles.size(), 2);
        const Group *spotify = find("app:spotify");
        QVERIFY(spotify);
        QCOMPARE(spotify->name, QStringLiteral("Spotify"));   // no entry: the window's class
        QCOMPARE(find("unit:pipewire.service")->pids.size(), 2);
        QCOMPARE(find("unit:pipewire.service")->name, QStringLiteral("pipewire"));
        QCOMPARE(find("pid:1300")->kind, Kind::Background);
        QCOMPARE(find("unit:NetworkManager.service")->kind, Kind::System);
        QCOMPARE(find("pid:1")->kind, Kind::System);
        // Apps first, then background, then the system; by name within each.
        QCOMPARE(g.first().kind, Kind::App);
        QCOMPARE(g.first().name, QStringLiteral("Firefox"));
        QCOMPARE(g.last().kind, Kind::System);
    }
};

QTEST_GUILESS_MAIN(TestApps)
#include "tst_apps.moc"
